#include "server/application/command/cheats/add_gold.h"
#include "server/application/command/cheats/advance_day.h"
#include "server/application/command/cheats/advance_dungeon_level.h"
#include "server/application/command/cheats/care_all_animals.h"
#include "server/application/command/cheats/care_all_crops.h"
#include "server/application/command/cheats/complete_all_bundles.h"
#include "server/application/command/cheats/complete_bundle.h"
#include "server/application/command/cheats/heal_player.h"
#include "server/application/command/cheats/restore_energy.h"

#include <gtest/gtest.h>

#include <vector>

#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::command::AddGoldCommand;
using application::command::AdvanceDayCommand;
using application::command::AdvanceDungeonLevelCommand;
using application::command::CareAllCropsCommand;
using application::command::CompleteAllBundlesCommand;
using application::command::CompleteBundleCommand;
using application::command::HealPlayerCommand;
using application::command::RestoreEnergyCommand;
using application::community::CommunityCenterService;
using application::day::DayService;
using application::item::ItemRegistry;
using application::time::DayChanged;
using application::time::TimeEvents;
using application::time::TimeService;
using domain::community::CommunitySet;
using domain::community::KillCondition;
using domain::community::Requirement;
using domain::community::RequirementKind;
using domain::community::Reward;
using domain::community::RewardKind;
using domain::config::GameConfig;
using domain::farming::Crop;
using domain::farming::CropDefinition;
using domain::time::GameClock;
using domain::time::GameTime;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::MapId CAVERN_ONE{ 10 };
const core::MapId CAVERN_TWO{ 11 };

Requirement gold_requirement()
{
	return Requirement{ .kind = RequirementKind::DonateGold,
			    .item_id = {},
			    .min_quality = Quality::BASE,
			    .quantity = 0,
			    .amount = 100,
			    .enemy_id = {},
			    .condition = KillCondition::None };
}

Reward gold_reward(const std::int32_t amount)
{
	Reward reward;
	reward.kind = RewardKind::Gold;
	reward.amount = amount;
	return reward;
}
} // namespace

// Comprueba que el cheat de oro modifique solo al jugador existente.
TEST(CheatCommandsTest, AddGoldChangesOnlyExistingPlayers)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER, "Player");
	player.set_gold(50);
	auto command = AddGoldCommand(PLAYER, players, 250);

	EXPECT_EQ(command.name(), "add_gold");
	command.execute();
	EXPECT_EQ(player.get_gold(), 300);

	AddGoldCommand(core::PlayerId{ 99 }, players, 100).execute();
	EXPECT_EQ(player.get_gold(), 300);

	// Un monto negativo descuenta oro, sin dejar el saldo por debajo de cero.
	AddGoldCommand(PLAYER, players, -125).execute();
	EXPECT_EQ(player.get_gold(), 175);
	AddGoldCommand(PLAYER, players, -1000).execute();
	EXPECT_EQ(player.get_gold(), 0);
}

// Comprueba que curar rellene la vida sin alterar la energía.
TEST(CheatCommandsTest, HealPlayerRestoresHealthOnly)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER, "Player");
	const auto full = player.get_max_health();
	player.set_vitals({ .health = 1,
			    .max_health = full,
			    .energy = 3,
			    .max_energy = player.get_max_energy() });

	HealPlayerCommand(PLAYER, players).execute();

	EXPECT_EQ(player.get_health(), full);
	EXPECT_EQ(player.get_energy(), 3);
}

// Comprueba que restaurar energía rellene la energía sin alterar la vida.
TEST(CheatCommandsTest, RestoreEnergyRestoresEnergyOnly)
{
	tests::FakePlayerManager players;
	auto &player = players.add(PLAYER, "Player");
	player.set_vitals({ .health = 4,
			    .max_health = player.get_max_health(),
			    .energy = 1,
			    .max_energy = player.get_max_energy() });

	RestoreEnergyCommand(PLAYER, players).execute();

	EXPECT_EQ(player.get_energy(), player.get_max_energy());
	EXPECT_EQ(player.get_health(), 4);
}

// Comprueba que el cheat de caverna traslade al jugador al siguiente nivel.
TEST(CheatCommandsTest, AdvanceDungeonLevelMovesToNextLevel)
{
	World world{ 4.0 };
	world.add_map(tests::walkable_map(CAVERN_ONE, "Cavern 1", 4, 4,
					  MapType::Cavern, 1));
	world.add_map(tests::walkable_map(CAVERN_TWO, "Cavern 2", 4, 4,
					  MapType::Cavern, 2));
	world.add_map(tests::walkable_map(core::MapId{ 12 }, "Town", 4, 4,
					  MapType::Town));
	auto *player =
		world.add_player(PLAYER, tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_position({ CAVERN_ONE, { 1, 1 } });

	AdvanceDungeonLevelCommand(PLAYER, world).execute();

	EXPECT_EQ(player->get_position().map_id, CAVERN_TWO);

	player->set_position({ core::MapId{ 99 }, { 1, 1 } });
	AdvanceDungeonLevelCommand(PLAYER, world).execute();
	EXPECT_EQ(player->get_position().map_id, core::MapId{ 99 });

	// Fuera de la caverna el cheat no hace nada.
	player->set_position({ core::MapId{ 12 }, { 1, 1 } });
	AdvanceDungeonLevelCommand(PLAYER, world).execute();
	EXPECT_EQ(player->get_position().map_id, core::MapId{ 12 });
}

// Comprueba que el cheat de cultivos riegue todas las plantas del mundo.
TEST(CheatCommandsTest, CareAllCropsWatersEveryPlantedCrop)
{
	World world{ 4.0 };
	auto map = tests::walkable_map(core::MapId{ 0 }, "Farm", 4, 4,
				       MapType::Farm);
	Tile tile{};
	tile.properties.walkable = true;
	tile.properties.tillable = true;
	tile.properties.plantable = true;
	map->set_tile({ 1, 1 }, tile);
	ASSERT_TRUE(map->till({ 1, 1 }));

	const CropDefinition definition{ .id = "potato",
					 .seed_id =
						 core::ItemId{ "potato_seed" },
					 .product_id = core::ItemId{ "potato" },
					 .growth_days = 4,
					 .waterings_per_day = 2,
					 .tolerates_skipped_watering = false,
					 .notes = {} };
	ASSERT_TRUE(map->plant({ 1, 1 }, Crop{ definition }));
	world.add_map(std::move(map));

	CareAllCropsCommand(world).execute();

	const auto *crop = world.find_map(core::MapId{ 0 })->crop_at({ 1, 1 });
	ASSERT_NE(crop, nullptr);
	EXPECT_EQ(crop->get_waterings_today(), 2);
	EXPECT_FALSE(crop->needs_water());
}

// Comprueba que el cheat de bundle complete solo el identificativo solicitado.
TEST(CheatCommandsTest, CompleteBundleAffectsOnlyTheRequestedSet)
{
	tests::FakePlayerManager players;
	const ItemRegistry items;
	const std::vector<CommunitySet> sets{
		{ "crops", "Crops", { gold_requirement() }, gold_reward(500) },
		{ "animals",
		  "Animals",
		  { gold_requirement() },
		  gold_reward(300) },
	};
	const GameConfig config;
	CommunityCenterService community{ players, items, sets, config };
	auto &player = players.add(PLAYER, "Player");
	player.set_gold(100);

	CompleteBundleCommand(community, "crops").execute();

	EXPECT_TRUE(community.center().set_complete(0));
	EXPECT_TRUE(community.center().set_claimed(0));
	EXPECT_FALSE(community.center().set_complete(1));
	EXPECT_FALSE(community.center().set_claimed(1));
	EXPECT_EQ(player.get_gold(), 600);

	// Repetir el cheat o usar un ID inexistente no entrega más recompensas.
	CompleteBundleCommand(community, "crops").execute();
	CompleteBundleCommand(community, "missing").execute();
	EXPECT_EQ(player.get_gold(), 600);
	EXPECT_FALSE(community.center().set_complete(1));
}

// Comprueba que el cheat global complete todos los bundles.
TEST(CheatCommandsTest, CompleteAllBundlesCompletesEverySet)
{
	tests::FakePlayerManager players;
	const ItemRegistry items;
	const std::vector<CommunitySet> sets{
		{ "crops", "Crops", { gold_requirement() }, gold_reward(500) },
		{ "animals",
		  "Animals",
		  { gold_requirement() },
		  gold_reward(300) },
	};
	const GameConfig config;
	CommunityCenterService community{ players, items, sets, config };
	auto &player = players.add(PLAYER, "Player");
	player.set_gold(100);

	CompleteAllBundlesCommand(community).execute();

	EXPECT_TRUE(community.center().all_complete());
	EXPECT_TRUE(community.center().all_claimed());
	EXPECT_EQ(player.get_gold(), 900);

	CompleteAllBundlesCommand(community).execute();
	EXPECT_EQ(player.get_gold(), 900);
}

// Comprueba que el cheat de día avance el reloj al día siguiente y deje a
// todos los jugadores con vida y energía completas, como si hubieran dormido.
TEST(CheatCommandsTest, AdvanceDaySkipsToNextDayFullyRested)
{
	tests::FakePlayerManager players;
	auto &awake = players.add(PLAYER, "Player");
	const int full_health = awake.get_max_health();
	const int full_energy = awake.get_max_energy();
	awake.set_vitals({ .health = 1,
			   .max_health = full_health,
			   .energy = 1,
			   .max_energy = full_energy });

	const core::PlayerId OTHER{ 2 };
	auto &fainted = players.add(OTHER, "Fainted");
	fainted.take_damage(fainted.get_max_health() + 1);
	ASSERT_TRUE(fainted.is_unconscious());

	World world{ 4.0 };
	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, 1.0 }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	int day_changes = 0;
	events.on_day_changed(
		[&day_changes](const DayChanged &) { ++day_changes; });

	AdvanceDayCommand(day).execute();

	EXPECT_EQ(time.now().day, 2U);
	EXPECT_EQ(time.now().hour, 6U);
	EXPECT_EQ(day_changes, 1);
	EXPECT_EQ(awake.get_health(), full_health);
	EXPECT_EQ(awake.get_energy(), full_energy);
	EXPECT_EQ(fainted.get_health(), fainted.get_max_health());
	EXPECT_EQ(fainted.get_energy(), fainted.get_max_energy());
	EXPECT_FALSE(awake.is_unconscious());
	EXPECT_FALSE(fainted.is_unconscious());
}
