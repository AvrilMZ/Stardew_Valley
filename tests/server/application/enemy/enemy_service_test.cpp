#include "server/application/enemy/enemy_service.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/config.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "../../../../server/domain/world/map/map.h"
#include "../../../../server/domain/world/map/spawn_zone.h"
#include "../../../../server/domain/world/map/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"
#include "tests/server/support/test_worlds.h"

using domain::enemy::AttackOutcome;
using application::enemy::EnemyService;
using domain::config::GameConfig;
using domain::enemy::Enemy;
using domain::enemy::EnemyKind;
using domain::enemy::FlameType;
using domain::world::Map;
using domain::world::MapType;
using domain::world::SpawnZoneType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId CAVERN_ID{ 10 };
constexpr int MAP_SIZE = 24;

GameConfig make_config()
{
	GameConfig config;
	for (auto &[kind, enemy_stats] : config.enemies) {
		(void)kind;
		enemy_stats.spawn_weight = 0;
	}
	config.skull.spawn_weight = 0;
	config.enemy_ai.move_speed_tiles_per_second = 1.0;
	config.enemy_ai.aggro_radius = 6.0;
	config.enemy_ai.groups_per_zone = 1;
	config.enemy_ai.blood_radius = 3.0;
	config.enemy_ai.blood_revive_seconds = 5.0;
	config.enemy_ai.grave_health_fraction = 0.20;
	return config;
}

GameConfig::EnemyStats
stats(const std::int32_t health, const std::int32_t damage,
      const std::int32_t weight, const std::int32_t min_group = 1,
      const std::int32_t max_group = 1, const std::int32_t min_cavern_level = 1,
      const double revive_seconds = 0.0, const double drop_chance = 0.0,
      const std::int32_t gold_reward = 0)
{
	return GameConfig::EnemyStats{
		.health = health,
		.damage = damage,
		.speed_multiplier = 1.0,
		.spawn_weight = weight,
		.min_group = min_group,
		.max_group = max_group,
		.min_cavern_level = min_cavern_level,
		.revive_seconds = revive_seconds,
		.drop_chance = drop_chance,
		.gold_reward = gold_reward,
	};
}

std::unique_ptr<Map> make_cavern(const int level = 1)
{
	return tests::walkable_map(
		CAVERN_ID, "Cavern Level " + std::to_string(level), MAP_SIZE,
		MAP_SIZE, MapType::Cavern, level);
}

void mark_spawn_tiles(Map &map, const SpawnZoneType type,
		      const math::Coordinate origin = { 1, 1 },
		      const int width = 8, const int height = 8)
{
	for (int y = origin.y; y < origin.y + height; ++y) {
		for (int x = origin.x; x < origin.x + width; ++x) {
			Tile tile = *map.tile_at({ x, y });
			if (type == SpawnZoneType::Monsters) {
				tile.properties.spawn_zone = true;
			} else {
				tile.properties.mineral_zone = true;
			}
			map.set_tile({ x, y }, tile);
		}
	}
}

class EnemyFixture {
    public:
	explicit EnemyFixture(GameConfig config, const int level = 1)
		: config(std::move(config))
		, world(4.0)
		, service(players, world, this->config)
	{
		world.add_map(make_cavern(level));
		player = &players.add(PLAYER_ID, "Player");
		player->set_position(domain::world::MapPosition{
			CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	}

	Map *map()
	{
		return world.find_map(CAVERN_ID);
	}

	std::vector<const Enemy *> enemies()
	{
		return service.all();
	}

	const Enemy *first_of(const EnemyKind kind)
	{
		for (const Enemy *enemy : service.all()) {
			// cppcheck-suppress useStlAlgorithm
			if (enemy->get_kind() == kind) {
				return enemy;
			}
		}
		return nullptr;
	}

	GameConfig config;
	World world;
	tests::FakePlayerManager players;
	EnemyService service;
	domain::player::Player *player{ nullptr };
};

} // namespace

// Comprueba que los enemigos aparezcan sólo en los tiles marcados para spawn.
TEST(EnemyServiceTest, SpawnsOnlyOnMarkedTiles)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters,
			 math::Coordinate{ 3, 4 }, 5, 6);

	fixture.service.spawn_enemies();

	ASSERT_EQ(fixture.service.count(), 1U);
	const Enemy *enemy = fixture.enemies().front();
	EXPECT_EQ(enemy->get_kind(), EnemyKind::Skeleton);
	EXPECT_GE(enemy->get_position().coordinate.x, 3);
	EXPECT_LT(enemy->get_position().coordinate.x, 8);
	EXPECT_GE(enemy->get_position().coordinate.y, 4);
	EXPECT_LT(enemy->get_position().coordinate.y, 10);
}

// Comprueba que los tiles marcados sólo para minerales no generen enemigos.
TEST(EnemyServiceTest, IgnoresMineralZones)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Minerals);

	fixture.service.spawn_enemies();

	EXPECT_EQ(fixture.service.count(), 0U);
}

// Comprueba que los orcos aparezcan en grupos de entre 3 y 6.
TEST(EnemyServiceTest, OrcsSpawnInGroups)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("orc", stats(10, 1, 100, 3, 6));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);

	fixture.service.spawn_enemies();

	EXPECT_GE(fixture.service.count(), 3U);
	EXPECT_LE(fixture.service.count(), 6U);
	for (const Enemy *enemy : fixture.enemies()) {
		EXPECT_EQ(enemy->get_kind(), EnemyKind::Orc);
	}
}

// Comprueba que los vampiros aparezcan en pareja y queden vinculados.
TEST(EnemyServiceTest, VampiresSpawnAsLinkedPairs)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("vampire_female", stats(10, 4, 50));
	config.enemies.insert_or_assign("vampire_male", stats(10, 6, 50));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);

	fixture.service.spawn_enemies();

	ASSERT_EQ(fixture.service.count(), 2U);
	const Enemy *female = fixture.first_of(EnemyKind::VampireFemale);
	const Enemy *male = fixture.first_of(EnemyKind::VampireMale);
	ASSERT_NE(female, nullptr);
	ASSERT_NE(male, nullptr);
	ASSERT_TRUE(female->get_partner_id().has_value());
	ASSERT_TRUE(male->get_partner_id().has_value());
	EXPECT_EQ(*female->get_partner_id(), male->get_id());
	EXPECT_EQ(*male->get_partner_id(), female->get_id());
}

// Comprueba que sólo haya una calavera por cuarto aunque haya varias zonas.
TEST(EnemyServiceTest, SpawnsAtMostOneSkullPerRoom)
{
	GameConfig config = make_config();
	config.skull.spawn_weight = 100;
	config.enemy_ai.groups_per_zone = 3;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);

	fixture.service.spawn_enemies();

	ASSERT_EQ(fixture.service.count(), 1U);
	const Enemy *skull = fixture.enemies().front();
	EXPECT_EQ(skull->get_kind(), EnemyKind::Skull);
	EXPECT_NE(skull->get_flame(), FlameType::None);
	EXPECT_GT(skull->get_damage(), 0);

	const AttackOutcome result =
		fixture.service.damage_enemy(skull->get_id(), 99999);
	EXPECT_TRUE(result.hit);
	EXPECT_FALSE(result.target_died);
	EXPECT_TRUE(fixture.service.find(skull->get_id())->is_alive());
}

// Comprueba que el perseguidor recorte primero el eje más lejano.
TEST(EnemyServiceTest, ChasesAlongTheFarthestCartesianAxis)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 20.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *enemy = fixture.enemies().front();
	const math::Coordinate start = enemy->get_position().coordinate;
	fixture.player->set_position(domain::world::MapPosition{
		CAVERN_ID, { start.x + 5, start.y + 2 } });

	fixture.service.update(std::chrono::duration<double>{ 1.1 });

	ASSERT_EQ(fixture.service.count(), 1U);
	const Enemy *moved = fixture.enemies().front();
	EXPECT_EQ(moved->get_position().coordinate.x, start.x + 1);
	EXPECT_EQ(moved->get_position().coordinate.y, start.y);
}

// Comprueba que el enemigo avance en unidades y conserve el tile hasta
// pasar la mitad del siguiente, igual que el jugador.
TEST(EnemyServiceTest, MovesInUnitsAndUpdatesTileWhenPassingHalfTile)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 20.0;
	config.enemy_ai.move_speed_tiles_per_second = 1.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *enemy = fixture.enemies().front();
	const math::Coordinate start = enemy->get_position().coordinate;
	fixture.player->set_position(domain::world::MapPosition{
		CAVERN_ID, { start.x + 5, start.y } });

	fixture.service.update(std::chrono::duration<double>{ 0.25 });

	const Enemy *quarter = fixture.enemies().front();
	EXPECT_EQ(quarter->get_position().coordinate, start);
	EXPECT_EQ(quarter->get_units().x,
		  start.x * UNITS_PER_TILE + UNITS_PER_TILE / 4);
	EXPECT_TRUE(quarter->get_movement().is_moving);

	fixture.service.update(std::chrono::duration<double>{ 0.75 });

	const Enemy *completed = fixture.enemies().front();
	EXPECT_EQ(completed->get_position().coordinate,
		  (math::Coordinate{ start.x + 1, start.y }));
	EXPECT_EQ(completed->get_units().x, (start.x + 1) * UNITS_PER_TILE);
}

// Comprueba que sin un jugador cercano el movimiento sea aleatorio y no
// abandone los límites del mapa.
TEST(EnemyServiceTest, WandersInsideTheMapWithoutANearbyPlayer)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 1.0;
	config.enemy_ai.move_speed_tiles_per_second = 4.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	fixture.service.update(std::chrono::duration<double>{ 10.0 });

	ASSERT_EQ(fixture.service.count(), 1U);
	const Enemy *enemy = fixture.enemies().front();
	EXPECT_TRUE(fixture.map()->in_bounds(enemy->get_position().coordinate));
}

// Comprueba que el perseguidor rodee un tile colisionable en lugar de
// atravesarlo o quedarse bloqueado contra él.
TEST(EnemyServiceTest, ReroutesWhenPreferredDirectionIsBlocked)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 20.0;
	config.enemy_ai.move_speed_tiles_per_second = 1.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters,
			 math::Coordinate{ 5, 5 }, 1, 1);

	Tile blocked{};
	blocked.properties.walkable = false;
	fixture.map()->set_tile(math::Coordinate{ 6, 5 }, blocked);
	fixture.player->set_position(
		domain::world::MapPosition{ CAVERN_ID, { 9, 5 } });

	fixture.service.spawn_enemies();
	ASSERT_EQ(fixture.service.count(), 1U);
	const Enemy *enemy = fixture.enemies().front();
	ASSERT_EQ(enemy->get_position().coordinate,
		  (math::Coordinate{ 5, 5 }));

	fixture.service.update(std::chrono::duration<double>{ 1.1 });

	const Enemy *moved = fixture.enemies().front();
	EXPECT_EQ(moved->get_position().coordinate,
		  (math::Coordinate{ 5, 4 }));
	EXPECT_TRUE(
		fixture.map()->is_walkable(moved->get_position().coordinate));
}

// Comprueba que un enemigo nunca cruce un tile no transitable al perseguir.
TEST(EnemyServiceTest, NeverCrossesNonWalkableTilesWhileChasing)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 30.0;
	config.enemy_ai.move_speed_tiles_per_second = 4.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters,
			 math::Coordinate{ 5, 5 }, 1, 1);

	Tile blocked{};
	blocked.properties.walkable = false;
	for (int y = 0; y < MAP_SIZE; ++y) {
		fixture.map()->set_tile(math::Coordinate{ 10, y }, blocked);
	}
	fixture.player->set_position(
		domain::world::MapPosition{ CAVERN_ID, { 20, 10 } });

	fixture.service.spawn_enemies();
	ASSERT_EQ(fixture.service.count(), 1U);

	fixture.service.update(std::chrono::duration<double>{ 10.0 });

	const Enemy *enemy = fixture.enemies().front();
	EXPECT_LT(enemy->get_position().coordinate.x, 10);
	EXPECT_TRUE(fixture.map()->in_bounds(
		enemy->get_position().coordinate));
	EXPECT_TRUE(
		fixture.map()->is_walkable(enemy->get_position().coordinate));
}

// Comprueba que el enemigo se detenga al alcance de ataque en lugar de
// seguir avanzando sobre el jugador.
TEST(EnemyServiceTest, StopsMovingWhenPlayerIsInAttackRange)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.move_speed_tiles_per_second = 4.0;
	config.enemy_ai.attack_radius = 1.5;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters,
			 math::Coordinate{ 5, 5 }, 1, 1);
	fixture.player->set_position(
		domain::world::MapPosition{ CAVERN_ID, { 6, 5 } });

	fixture.service.spawn_enemies();
	ASSERT_EQ(fixture.service.count(), 1U);

	fixture.service.update(std::chrono::duration<double>{ 1.0 });

	const Enemy *enemy = fixture.enemies().front();
	EXPECT_EQ(enemy->get_position().coordinate,
		  (math::Coordinate{ 5, 5 }));
	EXPECT_FALSE(enemy->get_movement().is_moving);
}

// Comprueba que el enemigo frene a mitad de tile si el jugador entra en el
// radio de ataque, en lugar de terminar encima suyo.
TEST(EnemyServiceTest, StopsMidTileWhenPlayerEntersAttackRange)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemy_ai.aggro_radius = 20.0;
	config.enemy_ai.move_speed_tiles_per_second = 1.0;
	config.enemy_ai.attack_radius = 1.5;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters,
			 math::Coordinate{ 5, 5 }, 1, 1);
	fixture.player->set_position(
		domain::world::MapPosition{ CAVERN_ID, { 10, 5 } });

	fixture.service.spawn_enemies();
	ASSERT_EQ(fixture.service.count(), 1U);

	fixture.service.update(std::chrono::duration<double>{ 0.25 });

	const Enemy *enemy = fixture.enemies().front();
	const math::Coordinate mid_tile = enemy->get_units();
	ASSERT_EQ(mid_tile, (math::Coordinate{ 5 * UNITS_PER_TILE + 4,
					       5 * UNITS_PER_TILE }));

	fixture.player->set_position(
		domain::world::MapPosition{ CAVERN_ID, { 6, 5 } });
	fixture.service.update(std::chrono::duration<double>{ 1.0 });

	const Enemy *stopped = fixture.enemies().front();
	EXPECT_EQ(stopped->get_units(), mid_tile);
	EXPECT_FALSE(stopped->get_movement().is_moving);
}

// Comprueba que un esqueleto reviva pasado su tiempo configurado.
TEST(EnemyServiceTest, SkeletonRevivesAfterItsDelay)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100, 1, 1, 1, 5.0));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *enemy = fixture.enemies().front();
	const core::EnemyId id = enemy->get_id();
	const AttackOutcome death = fixture.service.damage_enemy(id, 999);
	ASSERT_TRUE(death.target_died);
	ASSERT_FALSE(fixture.service.find(id)->is_alive());

	fixture.service.update(std::chrono::duration<double>{ 4.0 });
	EXPECT_FALSE(fixture.service.find(id)->is_alive());

	fixture.service.update(std::chrono::duration<double>{ 1.5 });
	const Enemy *revived = fixture.service.find(id);
	ASSERT_TRUE(revived->is_alive());
	EXPECT_EQ(revived->get_health(), revived->get_max_health());
}

// Un esqueleto no revive encima de un jugador parado en su tile.
TEST(EnemyServiceTest, SkeletonWaitsWhilePlayerStandsOnItsTile)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100, 1, 1, 1, 5.0));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *spawned = fixture.enemies().front();
	const core::EnemyId id = spawned->get_id();
	const math::Coordinate corpse_units = spawned->get_units();
	ASSERT_TRUE(fixture.service.damage_enemy(id, 999).target_died);

	fixture.player->set_units(corpse_units);
	fixture.service.update(std::chrono::duration<double>{ 6.0 });
	ASSERT_NE(fixture.service.find(id), nullptr);
	EXPECT_FALSE(fixture.service.find(id)->is_alive());

	fixture.player->set_position(domain::world::MapPosition{
		CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	fixture.service.update(std::chrono::duration<double>{ 5.0 });
	ASSERT_NE(fixture.service.find(id), nullptr);
	EXPECT_TRUE(fixture.service.find(id)->is_alive());
}

// Basta con que el área del jugador toque la tile del cadáver: aunque su
// posición mayoritaria ya sea la siguiente, la reaparición se pospone.
TEST(EnemyServiceTest, SkeletonWaitsForPlayerStraddlingItsTile)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100, 1, 1, 1, 5.0));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *spawned = fixture.enemies().front();
	const core::EnemyId id = spawned->get_id();
	const math::Coordinate corpse_units = spawned->get_units();
	ASSERT_TRUE(fixture.service.damage_enemy(id, 999).target_died);

	fixture.player->set_units(math::Coordinate{
		corpse_units.x + UNITS_PER_TILE / 2, corpse_units.y });
	fixture.service.update(std::chrono::duration<double>{ 6.0 });

	ASSERT_NE(fixture.service.find(id), nullptr);
	EXPECT_FALSE(fixture.service.find(id)->is_alive());
}

// Comprueba que al morir un vampiro su pareja entre en frenesí.
TEST(EnemyServiceTest, VampirePartnerEntersFrenzy)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("vampire_female", stats(10, 4, 50));
	config.enemies.insert_or_assign("vampire_male", stats(10, 6, 50));
	config.frenzy.female_speed_multiplier = 2.0;
	config.frenzy.male_damage_multiplier = 3.0;
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *female = fixture.first_of(EnemyKind::VampireFemale);
	const Enemy *male = fixture.first_of(EnemyKind::VampireMale);
	ASSERT_NE(female, nullptr);
	ASSERT_NE(male, nullptr);
	const core::EnemyId male_id = male->get_id();
	const std::int32_t base_damage = male->get_damage();

	const AttackOutcome result =
		fixture.service.damage_enemy(female->get_id(), 999);
	ASSERT_TRUE(result.target_died);

	const Enemy *frenzied = fixture.service.find(male_id);
	ASSERT_NE(frenzied, nullptr);
	EXPECT_TRUE(frenzied->is_alive());
	EXPECT_TRUE(frenzied->is_frenzied());
	EXPECT_EQ(frenzied->get_damage(), base_damage * 3);
}

// Comprueba que un vampiro muerto reviva si cae sangre cerca.
TEST(EnemyServiceTest, DeadVampireRevivesAfterNearbyBlood)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("vampire_female", stats(10, 4, 50));
	config.enemies.insert_or_assign("vampire_male", stats(10, 6, 50));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *female = fixture.first_of(EnemyKind::VampireFemale);
	ASSERT_NE(female, nullptr);
	const core::EnemyId female_id = female->get_id();
	const core::EnemyId male_id =
		fixture.first_of(EnemyKind::VampireMale)->get_id();

	ASSERT_TRUE(fixture.service.damage_enemy(female_id, 999).target_died);
	ASSERT_FALSE(fixture.service.find(female_id)->is_alive());

	// La sangre de un jugador herido cerca alcanza a la vampira muerta.
	fixture.player->set_position(female->get_position());
	fixture.service.notify_player_gravely_wounded(PLAYER_ID);
	// La sangre ya programó el revive: el jugador se aparta para no
	// ocupar la tile donde debe reaparecer.
	fixture.player->set_position(domain::world::MapPosition{
		CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	fixture.service.update(std::chrono::duration<double>{ 5.5 });

	EXPECT_TRUE(fixture.service.find(female_id)->is_alive());
	EXPECT_TRUE(fixture.service.find(male_id)->is_alive());
}

// Comprueba que la sangre de un jugador ya herido al morir el vampiro también
// alcance para revivirlo.
TEST(EnemyServiceTest, AlreadyWoundedPlayerCanReviveADeadVampire)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("vampire_female", stats(10, 4, 50));
	config.enemies.insert_or_assign("vampire_male", stats(10, 6, 50));
	EnemyFixture fixture{ config };
	mark_spawn_tiles(*fixture.map(), SpawnZoneType::Monsters);
	fixture.service.spawn_enemies();

	const Enemy *female = fixture.first_of(EnemyKind::VampireFemale);
	ASSERT_NE(female, nullptr);
	const core::EnemyId female_id = female->get_id();

	fixture.player->set_position(female->get_position());
	fixture.player->take_damage(90);

	ASSERT_TRUE(fixture.service.damage_enemy(female_id, 999).target_died);
	// El efecto de sangre ya programó el revive; el jugador se aparta para
	// dejar libre la tile de la vampira.
	fixture.player->set_position(domain::world::MapPosition{
		CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	fixture.service.update(std::chrono::duration<double>{ 5.5 });

	EXPECT_TRUE(fixture.service.find(female_id)->is_alive());
}

// El identificador de configuración lo define el comportamiento de cada tipo,
// sin duplicarlo en la entidad de dominio.
TEST(EnemyServiceTest, ExposesConfigIdFromBehavior)
{
	GameConfig config = make_config();
	config.enemies.insert_or_assign("skeleton", stats(10, 1, 100));
	config.enemies.insert_or_assign("orc", stats(10, 1, 100));
	EnemyFixture fixture{ config };

	EXPECT_EQ(fixture.service.enemy_type(EnemyKind::Skeleton), "skeleton");
	EXPECT_EQ(fixture.service.enemy_type(EnemyKind::Orc), "orc");
	EXPECT_EQ(fixture.service.enemy_type(EnemyKind::VampireFemale),
		  "vampire_female");
	EXPECT_EQ(fixture.service.enemy_type(EnemyKind::VampireMale),
		  "vampire_male");
	EXPECT_EQ(fixture.service.enemy_type(EnemyKind::Skull), "skull");
}
