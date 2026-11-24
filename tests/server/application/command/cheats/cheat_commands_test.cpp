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
using domain::config::GameConfig;
using domain::community::CommunitySet;
using domain::farming::Crop;
using domain::farming::CropDefinition;
using domain::time::GameTime;
using domain::world::MapType;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::MapId CAVERN_ONE{ 10 };
const core::MapId CAVERN_TWO{ 11 };

domain::community::Requirement gold_requirement()
{
	return domain::community::Requirement{
		.kind = domain::community::RequirementKind::DonateGold,
		.item_id = {},
		.min_quality = Quality::BASE,
		.quantity = 0,
		.amount = 100,
		.enemy_id = {},
		.condition = domain::community::KillCondition::None
	};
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
	auto *player = world.add_player(PLAYER, tests::make_character("Player"));
	ASSERT_NE(player, nullptr);
	player->set_position({ CAVERN_ONE, { 1, 1 } });

	AdvanceDungeonLevelCommand(PLAYER, world).execute();

	EXPECT_EQ(player->get_position().map_id, CAVERN_TWO);

	player->set_position({ core::MapId{ 99 }, { 1, 1 } });
	AdvanceDungeonLevelCommand(PLAYER, world).execute();
	EXPECT_EQ(player->get_position().map_id, core::MapId{ 99 });
}

// Comprueba que el cheat de cultivos riegue todas las plantas del mundo.
TEST(CheatCommandsTest, CareAllCropsWatersEveryPlantedCrop)
{
	World world{ 4.0 };
	auto map = tests::walkable_map(core::MapId{ 0 }, "Farm", 4, 4,
				       MapType::Farm);
	domain::world::Tile tile{};
	tile.properties.walkable = true;
	tile.properties.tillable = true;
	tile.properties.plantable = true;
	map->set_tile({ 1, 1 }, tile);
	ASSERT_TRUE(map->till({ 1, 1 }));

	const CropDefinition definition{ .id = "potato",
					 .seed_id = core::ItemId{ "potato_seed" },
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
	const application::item::ItemRegistry items;
	const std::vector<CommunitySet> sets{
		{ "crops", "Crops", { gold_requirement() }, {} },
		{ "animals", "Animals", { gold_requirement() }, {} },
	};
	const GameConfig config;
	application::community::CommunityCenterService community{ players,
								  items, sets,
								  config };

	CompleteBundleCommand(community, "crops").execute();

	EXPECT_TRUE(community.center().set_complete(0));
	EXPECT_FALSE(community.center().set_complete(1));

	CompleteBundleCommand(community, "missing").execute();
	EXPECT_FALSE(community.center().set_complete(1));
}

// Comprueba que el cheat global complete todos los bundles.
TEST(CheatCommandsTest, CompleteAllBundlesCompletesEverySet)
{
	tests::FakePlayerManager players;
	const application::item::ItemRegistry items;
	const std::vector<CommunitySet> sets{
		{ "crops", "Crops", { gold_requirement() }, {} },
		{ "animals", "Animals", { gold_requirement() }, {} },
	};
	const GameConfig config;
	application::community::CommunityCenterService community{ players,
								  items, sets,
								  config };

	CompleteAllBundlesCommand(community).execute();

	EXPECT_TRUE(community.center().all_complete());
}

// Comprueba que el cheat de día avance el reloj al día siguiente.
TEST(CheatCommandsTest, AdvanceDaySkipsToNextDay)
{
	tests::FakePlayerManager players;
	World world{ 4.0 };
	application::time::TimeEvents events;
	application::time::TimeService time{
		domain::time::GameClock{ GameTime{}, 1.0 }, events
	};
	const GameConfig config;
	application::day::DayService day{ time, events, players, world,
					 config };

	AdvanceDayCommand(day).execute();

	EXPECT_EQ(time.now().day, 2U);
	EXPECT_EQ(time.now().hour, 6U);
}
