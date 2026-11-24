#include "server/application/animal/animal_service.h"
#include "server/application/command/cheats/care_all_animals.h"

#include <gtest/gtest.h>

#include <chrono>
#include <string>
#include <vector>

#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_worlds.h"

using application::animal::AnimalRegistry;
using application::animal::AnimalService;
using domain::animal::AnimalDefinition;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::world::MapType;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::PlayerId OTHER{ 2 };
const core::MapId FARM{ 0 };
const core::AnimalId CHICKEN{ "chicken" };
const core::AnimalId COW{ "cow" };
const core::ItemId EGG{ "egg" };
const core::ItemId MILK{ "milk" };

AnimalDefinition chicken(const core::ItemId &product,
			 const std::uint32_t days = 1)
{
	return AnimalDefinition{ .species = CHICKEN,
				 .product_id = product,
				 .accumulates_products = true,
				 .max_per_farm = 4,
				 .production_days = days };
}

AnimalDefinition cow(const core::ItemId &product,
		     const std::uint32_t days = 1)
{
	return AnimalDefinition{ .species = COW,
				 .product_id = product,
				 .max_per_farm = 4,
				 .production_days = days };
}
} // namespace

class AnimalServiceTest : public ::testing::Test {
    protected:
	tests::FakePlayerManager players;
	application::item::ItemRegistry items{ std::vector<Item>{
		{ core::ItemId{ "chicken" }, "Chicken", ItemCategory::Animal, 1,
		  false, false },
		{ core::ItemId{ "cow" }, "Cow", ItemCategory::Animal, 1, false,
		  false },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 50, true, true },
		{ MILK, "Milk", ItemCategory::AnimalProduct, 50, true, true },
	} };
	GameConfig config;
	AnimalRegistry registry{ { chicken(EGG), cow(MILK) }, items, config };
	World world{ 4.0 };
	AnimalService service{ players, world, items, registry };

	AnimalServiceTest()
	{
		world.add_map(tests::walkable_map(FARM, "Farm", 4, 4,
						  MapType::Farm));
		players.add(PLAYER, "Player");
		players.add(OTHER, "Other");
	}
};

// Comprueba que la concesión respete el tope por especie y devuelva los rechazos.
TEST_F(AnimalServiceTest, AddsAnimalsUpToCapacityAndRejectsTheRest)
{
	const auto first = service.add(PLAYER, CHICKEN, 6);
	EXPECT_EQ(first.granted, 4U);
	EXPECT_EQ(first.rejected, 2U);
	EXPECT_EQ(service.count(PLAYER, CHICKEN), 4U);

	const auto second = service.add(PLAYER, CHICKEN, 1);
	EXPECT_EQ(second.granted, 0U);
	EXPECT_EQ(second.rejected, 1U);
	EXPECT_EQ(service.capacity(COW), 4U);
	EXPECT_TRUE(service.defines(COW));
	EXPECT_FALSE(service.defines(core::AnimalId{ "ghost" }));
}

// Comprueba que no se agreguen animales a jugadores inexistentes, especies desconocidas o cantidad cero.
TEST_F(AnimalServiceTest, RejectsInvalidGrants)
{
	EXPECT_EQ(service.add(core::PlayerId{ 99 }, CHICKEN, 1).rejected, 1U);
	EXPECT_EQ(service.add(PLAYER, core::AnimalId{ "ghost" }, 1).rejected,
		  1U);
	EXPECT_EQ(service.add(PLAYER, CHICKEN, 0).granted, 0U);
	EXPECT_TRUE(service.animals(PLAYER).empty());
}

// Comprueba que los animales removidos dejen de contarse y que in_map solo devuelva los del mapa.
TEST_F(AnimalServiceTest, RemovesCountsAndFindsAnimalsByMap)
{
	ASSERT_EQ(service.add(PLAYER, COW, 3).granted, 3U);
	EXPECT_EQ(service.remove(PLAYER, COW, 2), 2U);
	EXPECT_EQ(service.count(PLAYER, COW), 1U);
	EXPECT_EQ(service.remove(PLAYER, COW, 5), 1U);
	EXPECT_EQ(service.remove(PLAYER, COW, 1), 0U);
	EXPECT_EQ(service.remove(core::PlayerId{ 99 }, COW, 1), 0U);

	ASSERT_EQ(service.add(OTHER, CHICKEN, 2).granted, 2U);
	EXPECT_EQ(service.in_map(FARM).size(), 2U);
	EXPECT_TRUE(service.in_map(core::MapId{ 99 }).empty());
}

// Comprueba que los huevos no lleguen solos al inventario: se acumulan en la
// gallina y se entregan todos cuando el jugador interactúa.
TEST_F(AnimalServiceTest, EggsWaitForInteractionAndAreAllCollected)
{
	ASSERT_EQ(service.add(PLAYER, CHICKEN, 1).granted, 1U);

	const auto first = service.advance_day();
	ASSERT_EQ(first.size(), 1U);
	EXPECT_EQ(first[0].player_id, PLAYER);
	EXPECT_EQ(first[0].animal_id, CHICKEN);
	EXPECT_EQ(first[0].product_id, EGG);
	EXPECT_EQ(first[0].ready_count, 1U);
	EXPECT_EQ(first[0].pending_count, 1U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 0U);

	const auto second = service.advance_day();
	ASSERT_EQ(second.size(), 1U);
	EXPECT_EQ(second[0].pending_count, 2U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 0U);
	EXPECT_TRUE(service.has_ready_animals(PLAYER));

	const auto collected = service.milk_ready(PLAYER);
	EXPECT_EQ(collected.product_id, EGG);
	EXPECT_EQ(collected.collected, 2U);
	EXPECT_EQ(collected.pending_ready, 0U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 2U);
	EXPECT_FALSE(service.has_ready_animals(PLAYER));
	EXPECT_EQ(service.milk_ready(PLAYER).collected, 0U);
}

// Comprueba que la recolección obtenga los huevos de todas las gallinas.
TEST_F(AnimalServiceTest, CollectsAccumulatedEggsFromEveryChicken)
{
	ASSERT_EQ(service.add(PLAYER, CHICKEN, 2).granted, 2U);
	(void)service.advance_day();
	(void)service.advance_day();
	(void)service.advance_day();

	EXPECT_EQ(service.milk_ready(PLAYER).collected, 6U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(EGG), 6U);
	EXPECT_FALSE(service.has_ready_animals(PLAYER));
}

// Comprueba que, si falta espacio, el excedente siga pendiente en la gallina.
TEST(AnimalServicePartialCollectionTest, LeavesRemainderWhenInventoryIsAlmostFull)
{
	const core::PlayerId player_id{ 1 };
	const core::MapId farm{ 0 };
	tests::FakePlayerManager players;

	std::vector<Item> definitions{
		{ core::ItemId{ "chicken" }, "Chicken", ItemCategory::Animal, 1,
		  false, false },
		{ EGG, "Egg", ItemCategory::AnimalProduct, 2, true, true },
	};
	for (int index = 0; index < 8; ++index) {
		definitions.push_back({ core::ItemId{ "filler" +
						      std::to_string(index) },
					"Filler", ItemCategory::Misc, 1, false,
					false });
	}

	application::item::ItemRegistry items{ definitions };
	GameConfig config;
	AnimalRegistry registry{ { chicken(EGG) }, items, config };
	World world{ 4.0 };
	AnimalService service{ players, world, items, registry };
	world.add_map(tests::walkable_map(farm, "Farm", 4, 4, MapType::Farm));
	players.add(player_id, "Player");

	domain::player::Player *player = players.find(player_id);
	ASSERT_NE(player, nullptr);
	for (int index = 0; index < 8; ++index) {
		const domain::item::ItemStack stack{
			.id = core::ItemId{ "filler" + std::to_string(index) },
			.quantity = 1,
			.quality = Quality::BASE
		};
		ASSERT_EQ(player->get_inventory().add(stack, 1), 0U);
	}

	ASSERT_EQ(service.add(player_id, CHICKEN, 1).granted, 1U);
	(void)service.advance_day();
	(void)service.advance_day();
	(void)service.advance_day();

	const auto collected = service.milk_ready(player_id);
	EXPECT_EQ(collected.collected, 2U);
	EXPECT_EQ(collected.pending_ready, 1U);
	EXPECT_EQ(player->get_inventory().count(EGG), 2U);
	ASSERT_EQ(service.animals(player_id).size(), 1U);
	EXPECT_EQ(service.animals(player_id).front().pending_products(), 1U);
	EXPECT_TRUE(service.has_ready_animals(player_id));
}

// Comprueba que los animales de interacción se reporten listos y se ordeñen una vez.
TEST_F(AnimalServiceTest, ReportsAndMilksReadyAnimals)
{
	ASSERT_EQ(service.add(PLAYER, COW, 1).granted, 1U);
	const auto notices = service.advance_day();

	ASSERT_EQ(notices.size(), 1U);
	EXPECT_EQ(notices[0].ready_count, 1U);
	EXPECT_EQ(notices[0].pending_count, 1U);
	EXPECT_TRUE(service.has_ready_animals(PLAYER));
	EXPECT_FALSE(service.has_ready_animals(OTHER));

	const auto milked = service.milk_ready(PLAYER);
	EXPECT_EQ(milked.collected, 1U);
	EXPECT_EQ(milked.product_id, MILK);
	EXPECT_EQ(milked.pending_ready, 0U);
	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(MILK), 1U);
	EXPECT_FALSE(service.has_ready_animals(PLAYER));
	EXPECT_FALSE(service.milk_ready(PLAYER).collected);
}

// Comprueba que el atajo de cuidado ordeñe a los animales de todos los jugadores.
TEST_F(AnimalServiceTest, CareAllMilksEveryPlayer)
{
	ASSERT_EQ(service.add(PLAYER, COW, 1).granted, 1U);
	ASSERT_EQ(service.add(OTHER, COW, 1).granted, 1U);
	(void)service.advance_day();
	service.care_all();

	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(MILK), 1U);
	EXPECT_EQ(players.find(OTHER)->get_inventory().count(MILK), 1U);
	EXPECT_FALSE(service.has_ready_animals(PLAYER));
	EXPECT_FALSE(service.has_ready_animals(OTHER));
}

// Comprueba que los animales sigan en la granja aunque su dueño se desconecte.
TEST_F(AnimalServiceTest, KeepsAnimalsAfterTheirOwnerDisconnects)
{
	ASSERT_EQ(service.add(PLAYER, CHICKEN, 2).granted, 2U);
	players.remove(PLAYER);

	EXPECT_TRUE(service.advance_day().empty());
	EXPECT_EQ(service.animals(PLAYER).size(), 2U);
	EXPECT_EQ(service.in_map(FARM).size(), 2U);
	EXPECT_EQ(service.milk_ready(PLAYER).collected, 0U);
}

// Comprueba que el cheat de cuidar animales ordeñe a todos los jugadores.
TEST_F(AnimalServiceTest, CareAllAnimalsCommandMilksEveryReadyAnimal)
{
	ASSERT_EQ(service.add(PLAYER, COW, 1).granted, 1U);
	ASSERT_EQ(service.add(OTHER, COW, 1).granted, 1U);
	(void)service.advance_day();

	application::command::CareAllAnimalsCommand command{ service };
	EXPECT_EQ(command.name(), "care_all_animals");
	command.execute();

	EXPECT_EQ(players.find(PLAYER)->get_inventory().count(MILK), 1U);
	EXPECT_EQ(players.find(OTHER)->get_inventory().count(MILK), 1U);
}

// Comprueba que actualizar el movimiento no saque a los animales del mapa de granja.
TEST_F(AnimalServiceTest, KeepsAnimalsInTheirMapAfterMovementUpdate)
{
	ASSERT_EQ(service.add(PLAYER, CHICKEN, 2).granted, 2U);
	service.update(std::chrono::duration<double>{ 0.1 });
	service.update(world, std::chrono::duration<double>{ 0.1 });

	EXPECT_EQ(service.in_map(FARM).size(), 2U);
}
