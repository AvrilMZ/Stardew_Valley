#include "server/infrastructure/game/command_handlers/day_handlers.h"

#include <gtest/gtest.h>

#include <memory>
#include <optional>

#include "common/protocol/client/message/msg_day_ok.h"
#include "server/application/day/day_service.h"
#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/time/game_clock.h"
#include "server/domain/time/game_time.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::day::DayService;
using application::time::TimeEvents;
using application::time::TimeService;
using domain::decoration::Bed;
using domain::time::GameClock;
using domain::time::GameTime;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::Tile;
using domain::world::World;
using Protocol::Client::Message::DayOK;

namespace
{
constexpr double GAME_MINUTES_PER_DAY = 20 * 60;
const core::MapId FARM{ 0 };
const core::ItemId BED{ "bed" };

double rate_for_day(const double real_minutes)
{
	return GAME_MINUTES_PER_DAY / (real_minutes * 60.0);
}

std::unique_ptr<Map> make_farm()
{
	auto map = std::make_unique<Map>(FARM, "Farm", 8, 8);
	for (int y = 0; y < 8; ++y) {
		for (int x = 0; x < 8; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

void add_bed(Map &map, const core::PlayerId owner)
{
	const auto bed_id = core::PlaceableId{ owner.value() };
	ASSERT_TRUE(map.add_placeable(std::make_unique<Bed>(
		bed_id, BED, MapPosition{ FARM, math::Coordinate{ 1, 1 } },
		math::Coordinate{ 2, 2 })));
	ASSERT_TRUE(map.assign_bed(owner, bed_id));
}

MapPosition bed_tile()
{
	return MapPosition{ FARM, math::Coordinate{ 1, 1 } };
}
} // namespace

// Comprueba que el mensaje de confirmación de día despierte/registre a quien ya estaba durmiendo.
TEST(DayHandlersTest, DayOkMessageConfirmsASleepingPlayer)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	add_bed(*map, core::PlayerId{ 2 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &first = players.add(core::PlayerId{ 1 },
				  tests::make_character("First"));
	auto &second = players.add(core::PlayerId{ 2 },
				   tests::make_character("Second"));
	first.set_position(bed_tile());
	second.set_position(bed_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	DayService day{ time, events, players, world };
	infrastructure::game::CommandHandler handler;
	infrastructure::game::DayHandlers::register_handlers(handler, day);

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));
	ASSERT_TRUE(day.is_waiting_for_day());

	// El segundo jugador ya está durmiendo, pero todavía no confirmó.
	auto *second_bed = world.find_bed(core::PlayerId{ 2 });
	ASSERT_NE(second_bed, nullptr);
	second_bed->sleep(second);
	EXPECT_TRUE(day.is_waiting_for_day());

	handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message, core::PlayerId{ 2 },
		std::nullopt, std::make_shared<DayOK>() });

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
	EXPECT_FALSE(first.is_sleeping());
	EXPECT_FALSE(second.is_sleeping());
	EXPECT_EQ(first.get_health(), 100);
	EXPECT_EQ(first.get_energy(), 100);
	EXPECT_EQ(second.get_health(), 100);
	EXPECT_EQ(second.get_energy(), 100);
}

// Comprueba que confirmar el cierre del día antes de dormir no cambie el estado del jugador.
TEST(DayHandlersTest, DayOkBeforeSleepingIsIgnored)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 },
				   tests::make_character("Player"));
	player.set_position(bed_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	DayService day{ time, events, players, world };
	infrastructure::game::CommandHandler handler;
	infrastructure::game::DayHandlers::register_handlers(handler, day);

	handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message, core::PlayerId{ 1 },
		std::nullopt, std::make_shared<DayOK>() });

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_TRUE(time.now() == (GameTime{ 1, 6, 0 }));
	EXPECT_FALSE(player.is_sleeping());
}
