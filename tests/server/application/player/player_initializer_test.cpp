#include "server/application/player/player_initializer.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "server/application/item/item_registry.h"
#include "tests/server/support/test_character.h"

using application::item::ItemRegistry;
using application::player::PlayerInitializer;
using domain::item::Item;
using domain::item::ItemCategory;

namespace
{
const core::ItemId PICKAXE{ "pickaxe" };
const core::ItemId WATERING_CAN{ "watering_can" };
const core::ItemId SHOVEL{ "shovel" };
const core::ItemId SWORD{ "sword" };

ItemRegistry make_registry()
{
	return ItemRegistry{ std::vector<Item>{
		{ PICKAXE, "Pickaxe", ItemCategory::Tool, 1, false, false,
		  false, false },
		{ WATERING_CAN, "Watering Can", ItemCategory::Tool, 1, false,
		  false, false, false },
		{ SHOVEL, "Shovel", ItemCategory::Tool, 1, false, false, false,
		  false },
		{ SWORD, "Sword", ItemCategory::Tool, 1, false, false, false,
		  false },
	} };
}

std::vector<core::ItemId> make_starting_items()
{
	return { PICKAXE, WATERING_CAN, SHOVEL, SWORD };
}

domain::player::Player make_player()
{
	return domain::player::Player{ core::PlayerId{ 1 },
				       tests::make_character("Player"),
				       domain::world::MapPosition{} };
}
} // namespace

// Comprueba que la inicialización entrega las herramientas configuradas en sus espacios esperados.
TEST(PlayerInitializerTest, AddsStartingTools)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, make_starting_items(), 0,
				       100 };
	auto player = make_player();

	initializer.initialize(player);

	const auto &inventory = player.get_inventory();
	EXPECT_EQ(inventory.capacity(), domain::inventory::HOTBAR_SLOTS);
	EXPECT_EQ(inventory.count(PICKAXE), 1);
	EXPECT_EQ(inventory.count(WATERING_CAN), 1);
	EXPECT_EQ(inventory.count(SHOVEL), 1);
	EXPECT_EQ(inventory.count(SWORD), 1);

	EXPECT_EQ(inventory.at(0).id, PICKAXE);
	EXPECT_EQ(inventory.at(1).id, WATERING_CAN);
	EXPECT_EQ(inventory.at(2).id, SHOVEL);
	EXPECT_EQ(inventory.at(3).id, SWORD);

	std::size_t used_slots = 0;
	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		if (!inventory.at(slot).empty()) {
			++used_slots;
		}
	}
	EXPECT_EQ(used_slots, 4U);
}

// Comprueba que el oro inicial aleatorio siempre respete el rango configurado.
TEST(PlayerInitializerTest, ChoosesGoldInsideConfiguredRange)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, {}, 0, 100 };

	for (int i = 0; i < 100; ++i) {
		auto player = make_player();
		initializer.initialize(player);
		EXPECT_GE(player.get_gold(), 0);
		EXPECT_LE(player.get_gold(), 100);
	}
}

// Comprueba que un rango con extremos iguales produzca esa cantidad fija de oro.
TEST(PlayerInitializerTest, SupportsFixedGoldRange)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry, {}, 42, 42 };
	auto player = make_player();

	initializer.initialize(player);

	EXPECT_EQ(player.get_gold(), 42);
}

// Comprueba que la configuración rechace artículos iniciales que no existen.
TEST(PlayerInitializerTest, RejectsUnknownStartingItems)
{
	const ItemRegistry registry = make_registry();

	EXPECT_THROW((PlayerInitializer{
			     registry, { core::ItemId{ "unknown" } }, 0, 100 }),
		     std::invalid_argument);
}

// Comprueba que la inicialización rechace rangos de oro negativos o invertidos.
TEST(PlayerInitializerTest, RejectsInvalidGoldRanges)
{
	const ItemRegistry registry = make_registry();

	EXPECT_THROW((PlayerInitializer{ registry, {}, -1, 100 }),
		     std::invalid_argument);
	EXPECT_THROW((PlayerInitializer{ registry, {}, 10, 5 }),
		     std::invalid_argument);
}

// Comprueba que la salud y la energía iniciales provengan de la configuración.
TEST(PlayerInitializerTest, AppliesConfiguredVitals)
{
	const ItemRegistry registry = make_registry();
	PlayerInitializer initializer{ registry,
				       {},
				       0,
				       100,
				       domain::player::Vitals{
					       .health = 40,
					       .max_health = 200,
					       .energy = 30,
					       .max_energy = 150 } };
	auto player = make_player();

	initializer.initialize(player);

	EXPECT_EQ(player.get_health(), 40);
	EXPECT_EQ(player.get_max_health(), 200);
	EXPECT_EQ(player.get_energy(), 30);
	EXPECT_EQ(player.get_max_energy(), 150);
}

// Comprueba que se rechacen valores iniciales de vitalidad fuera de sus máximos.
TEST(PlayerInitializerTest, RejectsInvalidVitals)
{
	const ItemRegistry registry = make_registry();

	EXPECT_THROW((PlayerInitializer{
			     registry,
			     {},
			     0,
			     100,
			     domain::player::Vitals{ .health = 10,
						     .max_health = 5,
						     .energy = 10,
						     .max_energy = 10 } }),
		     std::invalid_argument);
	EXPECT_THROW((PlayerInitializer{
			     registry,
			     {},
			     0,
			     100,
			     domain::player::Vitals{ .health = 10,
						     .max_health = 10,
						     .energy = 10,
						     .max_energy = 0 } }),
		     std::invalid_argument);
}
