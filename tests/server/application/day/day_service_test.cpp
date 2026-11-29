#include "server/application/day/day_service.h"
#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/time/game_clock.h"
#include "server/domain/time/game_time.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/tile.h"
#include "../../../../server/domain/world/map/tile_units.h"
#include "server/domain/world/world.h"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <string>
#include <utility>

#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using application::day::DayService;
using application::time::TimeEvents;
using application::time::TimeService;
using domain::config::GameConfig;
using domain::decoration::Bed;
using domain::time::GameClock;
using domain::time::GameTime;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::Tile;
using domain::world::World;

namespace
{
constexpr double GAME_MINUTES_PER_DAY = 20 * 60;
constexpr double TICK_SECONDS = 0.05;

const core::MapId FARM{ 0 };
const core::MapId HOME{ 1 };
const core::ItemId BED{ "bed" };

double rate_for_day(const double real_minutes)
{
	return GAME_MINUTES_PER_DAY / (real_minutes * 60.0);
}

std::chrono::duration<double> tick()
{
	return std::chrono::duration<double>{ TICK_SECONDS };
}

int ticks_for_day(const double real_minutes)
{
	return static_cast<int>((real_minutes * 60.0) / TICK_SECONDS);
}

void advance_to_day_end(TimeService &service, const double real_minutes)
{
	const int total_ticks = ticks_for_day(real_minutes);
	for (int i = 0; i < total_ticks - 1; ++i) {
		service.update(tick());
	}
}

std::unique_ptr<Map> make_map(const core::MapId id, std::string name,
			      const MapType type)
{
	return tests::walkable_map(id, std::move(name), 8, 8, type);
}

std::unique_ptr<Map> make_farm()
{
	return make_map(FARM, "Farm", MapType::Farm);
}

std::unique_ptr<Map> make_home()
{
	return make_map(HOME, "Home Interior", MapType::HomeInterior);
}

void add_bed(Map &map, const core::PlayerId owner)
{
	const auto bed_id = core::PlaceableId{ owner.value() };
	const auto bed_position = MapPosition{ FARM, math::Coordinate{ 1, 1 } };
	ASSERT_TRUE(map.add_placeable(std::make_unique<Bed>(
		bed_id, BED, bed_position, math::Coordinate{ 2, 2 })));
	ASSERT_TRUE(map.assign_bed(owner, bed_id));
}

MapPosition bed_tile()
{
	return MapPosition{ FARM, math::Coordinate{ 1, 1 } };
}

MapPosition spawn_tile()
{
	return MapPosition{ FARM, math::Coordinate{ 2, 2 } };
}

MapPosition far_tile()
{
	return MapPosition{ FARM, math::Coordinate{ 5, 5 } };
}
} // namespace

// Comprueba que el día termina a las 2:00 y aplica el descanso si nadie necesita confirmar.
TEST(DayServiceTest, EndsTheDayAtTwoWithoutWaitingForConfirmations)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(far_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	advance_to_day_end(time, 14.0);
	time.update(tick());

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_FALSE(time.is_paused());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
	EXPECT_EQ(player.get_health(), 50);
	EXPECT_EQ(player.get_energy(), 50);
	EXPECT_EQ(player.get_position(), spawn_tile());
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_FALSE(player.is_sleeping());
}

// Comprueba que dormir inicia la espera de confirmaciones sin pausar el reloj del juego.
TEST(DayServiceTest, SleepingStartsConfirmationWaitWhileTheClockKeepsRunning)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	add_bed(*map, core::PlayerId{ 2 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &sleeper = players.add(core::PlayerId{ 1 }, "Sleeper");
	auto &awake = players.add(core::PlayerId{ 2 }, "Awake");
	sleeper.set_position(bed_tile());
	awake.set_position(far_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));

	EXPECT_TRUE(day.is_waiting_for_day());
	EXPECT_TRUE(sleeper.is_sleeping());
	EXPECT_FALSE(time.is_paused());

	time.update(std::chrono::seconds{ 1 });

	EXPECT_TRUE(time.now() == (GameTime{ 1, 6, 1 }));
	EXPECT_TRUE(day.is_waiting_for_day());
}

// Comprueba que el día termina antes cuando todos los jugadores ya están durmiendo.
TEST(DayServiceTest, EarlyEndFinishesAsSoonAsEveryPlayerSleeps)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	add_bed(*map, core::PlayerId{ 2 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &first = players.add(core::PlayerId{ 1 }, "First");
	auto &second = players.add(core::PlayerId{ 2 }, "Second");
	first.set_position(bed_tile());
	second.set_position(far_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));
	ASSERT_TRUE(day.is_waiting_for_day());

	// Lejos de su cama no puede acostarse: su confirmación no cuenta.
	EXPECT_FALSE(day.sleep(core::PlayerId{ 2 }));
	EXPECT_TRUE(day.is_waiting_for_day());

	// Acostarse también deja al jugador listo. Al ser el último
	// conectado, el día termina inmediatamente.
	second.set_position(bed_tile());
	ASSERT_TRUE(day.sleep(core::PlayerId{ 2 }));

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_FALSE(time.is_paused());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
	EXPECT_EQ(first.get_health(), 100);
	EXPECT_EQ(first.get_energy(), 100);
	EXPECT_EQ(second.get_health(), 100);
	EXPECT_EQ(second.get_energy(), 100);
	EXPECT_EQ(first.get_position(), spawn_tile());
	EXPECT_EQ(second.get_position(), spawn_tile());
	EXPECT_FALSE(first.is_sleeping());
	EXPECT_FALSE(second.is_sleeping());
}

// Comprueba que single player puede adelantar el cierre del día al dormir.
TEST(DayServiceTest, SinglePlayerSleepingEndsTheDayImmediately)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(bed_tile());
	player.consume_energy(60);
	player.take_damage(40);

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	// No hace falta enviar DayOK: acostarse cierra el día.
	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_EQ(player.get_health(), 100);
	EXPECT_EQ(player.get_energy(), 100);
	EXPECT_EQ(player.get_position(), spawn_tile());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
}

// Una lámpara (o cualquier mueble) en el tile de spawn de la cama no debe
// dejar al jugador parado encima de ella al dormir.
TEST(DayServiceTest, SleepingAvoidsABlockedBedSpawn)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	map->add_cell(domain::world::MapCell{
		.position = spawn_tile().coordinate,
		.properties = TileProperties{ .walkable = false },
	});
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(bed_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));

	EXPECT_NE(player.get_position(), spawn_tile());
	EXPECT_LE(player.get_position().coordinate.distance_to(
			  bed_tile().coordinate),
		  2.0);
	const Map *farm = world.find_map(FARM);
	ASSERT_NE(farm, nullptr);
	EXPECT_TRUE(farm->is_walkable(player.get_position().coordinate));
	EXPECT_TRUE(farm->is_area_walkable(domain::world::TileUnits::origin(
		player.get_position().coordinate)));
}

// Comprueba que el cierre forzado deje inconscientes a quienes están
// despiertos y conserve el descanso de quienes duermen.
TEST(DayServiceTest, ForcedEndCollapsesAwakePlayersButKeepsSleepersRested)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	add_bed(*map, core::PlayerId{ 2 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &sleeper = players.add(core::PlayerId{ 1 }, "Sleeper");
	auto &awake = players.add(core::PlayerId{ 2 }, "Awake");
	sleeper.set_position(bed_tile());
	awake.set_position(far_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));
	ASSERT_TRUE(day.is_waiting_for_day());

	advance_to_day_end(time, 14.0);
	time.update(tick());

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
	EXPECT_EQ(sleeper.get_health(), 100);
	EXPECT_EQ(sleeper.get_energy(), 100);
	EXPECT_EQ(awake.get_health(), 50);
	EXPECT_EQ(awake.get_energy(), 50);
	EXPECT_EQ(sleeper.get_position(), spawn_tile());
	EXPECT_EQ(awake.get_position(), spawn_tile());
	EXPECT_FALSE(sleeper.is_sleeping());
	EXPECT_FALSE(awake.is_unconscious());
}

// Comprueba que el día termina cuando todos quedan inconscientes antes de las 2:00.
TEST(DayServiceTest, EndsTheDayEarlyWhenEveryPlayerIsUnconscious)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	add_bed(*map, core::PlayerId{ 2 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &first = players.add(core::PlayerId{ 1 }, "First");
	auto &second = players.add(core::PlayerId{ 2 }, "Second");
	first.set_position(far_tile());
	second.set_position(far_tile());
	first.take_damage(1000);
	second.take_damage(1000);
	ASSERT_TRUE(first.is_unconscious());
	ASSERT_TRUE(second.is_unconscious());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	day.update();

	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
	EXPECT_EQ(first.get_health(), 50);
	EXPECT_EQ(first.get_energy(), 50);
	EXPECT_EQ(second.get_health(), 50);
	EXPECT_EQ(second.get_energy(), 50);
	EXPECT_FALSE(first.is_unconscious());
	EXPECT_FALSE(second.is_unconscious());
}

// Comprueba que un jugador no pueda iniciar el sueño lejos de su propia cama.
TEST(DayServiceTest, CannotSleepAwayFromTheOwnBed)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(far_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	EXPECT_FALSE(day.sleep(core::PlayerId{ 1 }));
	EXPECT_FALSE(day.is_waiting_for_day());
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_EQ(player.get_position(), far_tile());
}

// Desde el lado opuesto de una cama ancha se puede dormir: la distancia se
// mide desde el footprint, no desde el tile de origen de la cama.
TEST(DayServiceTest, SleepingFromTheFarSideOfTheBedWorks)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });

	domain::world::MapElement bed_element;
	bed_element.type = domain::world::MapElementType::Bed;
	bed_element.position = bed_tile().coordinate;
	bed_element.footprint = math::Coordinate{ 2, 2 };
	map->add_element(std::move(bed_element));

	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	// Más lejos del tile de origen (3.16 tiles), pero a 2 tiles del área.
	player.set_position({ FARM, math::Coordinate{ 4, 2 } });

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));
	EXPECT_EQ(player.get_position(), spawn_tile());
}

// Comprueba que el respawn use el interior de la cabaña cuando el jugador no tiene cama.
TEST(DayServiceTest, RespawnsInHomeInteriorWhenPlayerHasNoBed)
{
	World world;
	world.add_map(make_home());

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(far_tile());
	player.take_damage(1000);
	ASSERT_TRUE(player.is_unconscious());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	day.update();

	EXPECT_FALSE(player.is_unconscious());
	EXPECT_EQ(player.get_position().map_id, HOME);
	EXPECT_EQ(player.get_position().coordinate, (math::Coordinate{ 4, 4 }));
}

// Comprueba que las actualizaciones de fin de día ocurran antes de avanzar al día siguiente.
TEST(DayServiceTest, DayEndUpdatesRunBeforeStartingTheNextDay)
{
	World world;
	auto map = make_farm();
	add_bed(*map, core::PlayerId{ 1 });
	world.add_map(std::move(map));

	tests::FakePlayerManager players;
	auto &player = players.add(core::PlayerId{ 1 }, "Player");
	player.set_position(bed_tile());

	TimeEvents events;
	TimeService time{ GameClock{ GameTime{}, rate_for_day(14.0) }, events };
	const GameConfig config;
	DayService day{ time, events, players, world, config };

	int updates = 0;
	GameTime observed{};
	day.on_day_end([&updates, &observed, &time]() {
		++updates;
		observed = time.now();
	});

	ASSERT_TRUE(day.sleep(core::PlayerId{ 1 }));

	EXPECT_EQ(updates, 1);
	EXPECT_TRUE(observed == (GameTime{ 1, 6, 0 }));
	EXPECT_TRUE(time.now() == (GameTime{ 2, 6, 0 }));
}
