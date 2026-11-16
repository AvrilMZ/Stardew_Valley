//
// Combate jugador-enemigo, recompensas de oro y cofres de caverna.
//

#include "server/application/enemy/combat_service.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/domain/config/game_config.h"
#include "server/domain/enemy/enemy.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map.h"
#include "server/domain/world/spawn_zone.h"
#include "server/domain/world/tile.h"
#include "server/domain/world/world.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::enemy::CombatResult;
using application::enemy::CombatService;
using application::enemy::EnemyAttackEvent;
using application::enemy::EnemyService;
using application::item::ItemRegistry;
using domain::config::GameConfig;
using domain::enemy::Enemy;
using domain::enemy::EnemyKind;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::player::Player;
using domain::player::Vitals;
using domain::world::Map;
using domain::world::MapPosition;
using domain::world::MapType;
using domain::world::SpawnZone;
using domain::world::SpawnZoneType;
using domain::world::Tile;
using domain::world::World;

namespace
{
const core::PlayerId PLAYER_ID{ 1 };
const core::MapId CAVERN_ID{ 10 };
const core::ItemId SWORD{ "sword" };
const core::ItemId PICKAXE{ "pickaxe" };
constexpr int MAP_SIZE = 20;

GameConfig make_config()
{
	GameConfig config;
	config.enemies.clear();
	config.skull.spawn_weight = 0;
	config.enemy_ai.move_speed_tiles_per_second = 1.0;
	config.enemy_ai.aggro_radius = 6.0;
	config.enemy_ai.groups_per_zone = 1;
	config.enemy_ai.attack_radius = 2.0;
	config.enemy_ai.attack_cooldown_seconds = 1.0;
	config.combat.player_attack_radius = 2.0;
	config.player.weapon_damage = 10;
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

Item make_item(std::string id, std::string name, const ItemCategory category)
{
	Item item;
	item.id = core::ItemId{ std::move(id) };
	item.name = std::move(name);
	item.category = category;
	return item;
}

Item make_tool(std::string id, std::string name, std::string tool_kind)
{
	Item item =
		make_item(std::move(id), std::move(name), ItemCategory::Tool);
	item.max_stack = 1;
	item.sellable = false;
	item.discardable = false;
	item.tool_kind = std::move(tool_kind);
	return item;
}

ItemRegistry make_items()
{
	return ItemRegistry{ std::vector<Item>{
		make_tool("sword", "Sword", "sword"),
		make_tool("pickaxe", "Pickaxe", "pickaxe"),
		make_item("coal", "Coal", ItemCategory::Material),
	} };
}

std::unique_ptr<Map> make_cavern(const int level = 1)
{
	auto map = std::make_unique<Map>(
		CAVERN_ID, "Cavern Level " + std::to_string(level), MAP_SIZE,
		MAP_SIZE, MapType::Cavern, level);
	for (int y = 0; y < MAP_SIZE; ++y) {
		for (int x = 0; x < MAP_SIZE; ++x) {
			Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}
	return map;
}

void add_zone(Map &map, const SpawnZoneType type,
	      const math::Coordinate origin = { 1, 1 }, const int width = 8,
	      const int height = 8)
{
	ASSERT_TRUE(map.add_spawn_zone(SpawnZone{
		.type = type,
		.origin = origin,
		.width = width,
		.height = height,
	}));
}

math::Coordinate adjacent_to(const math::Coordinate &coordinate)
{
	if (coordinate.y + 1 < MAP_SIZE) {
		return math::Coordinate{ coordinate.x, coordinate.y + 1 };
	}
	return math::Coordinate{ coordinate.x, coordinate.y - 1 };
}

class CombatFixture {
    public:
	explicit CombatFixture(GameConfig config)
		: config(std::move(config))
		, world(4.0)
		, items(make_items())
		, enemies(players, world, &this->config)
		, combat(players, items, world, enemies, &this->config)
	{
		world.add_map(make_cavern());
		player = &players.add(PLAYER_ID,
				      tests::make_character("Player"));
		player->set_position(MapPosition{
			CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	}

	Map *map()
	{
		return world.find_map(CAVERN_ID);
	}

	const Enemy *first_enemy()
	{
		const std::vector<const Enemy *> all = enemies.all();
		return all.empty() ? nullptr : all.front();
	}

	void give_selected(const core::ItemId &item_id)
	{
		ASSERT_EQ(player->get_inventory().add({ item_id, 1 }, 1), 0);
		ASSERT_TRUE(player->select_slot(0));
	}

	void spawn_next_to_player()
	{
		ASSERT_NE(first_enemy(), nullptr);
		player->set_position(MapPosition{
			CAVERN_ID, adjacent_to(first_enemy()->position.coordinate) });
	}

	GameConfig config;
	World world;
	tests::FakePlayerManager players;
	ItemRegistry items;
	EnemyService enemies;
	CombatService combat;
	Player *player{ nullptr };
};

} // namespace

// Comprueba que la espada haga exactamente el daño configurado.
TEST(CombatServiceTest, PlayerSwordUsesConfiguredDamage)
{
	GameConfig config = make_config();
	config.player.weapon_damage = 7;
	config.enemies.emplace("skeleton", stats(30, 5, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();
	fixture.give_selected(SWORD);

	const Enemy *enemy = fixture.first_enemy();
	ASSERT_NE(enemy, nullptr);

	const CombatResult result =
		fixture.combat.player_attack(PLAYER_ID,
					     enemy->position.coordinate);

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.hit);
	EXPECT_FALSE(result.target_died);
	EXPECT_EQ(result.damage, 7);
	EXPECT_EQ(fixture.enemies.find(enemy->id)->health, 23);
}

// Comprueba que sin una espada seleccionada no se ataque.
TEST(CombatServiceTest, RequiresSelectedSwordToAttack)
{
	GameConfig config = make_config();
	config.enemies.emplace("skeleton", stats(30, 5, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();
	fixture.give_selected(PICKAXE);

	const Enemy *enemy = fixture.first_enemy();
	ASSERT_NE(enemy, nullptr);

	const CombatResult result =
		fixture.combat.player_attack(PLAYER_ID,
					     enemy->position.coordinate);

	EXPECT_FALSE(result.handled);
	EXPECT_FALSE(result.hit);
	EXPECT_EQ(fixture.enemies.find(enemy->id)->health, 30);
}

// Comprueba que un enemigo fuera del alcance de la espada no reciba daño.
TEST(CombatServiceTest, PlayerAttackRespectsRadius)
{
	GameConfig config = make_config();
	config.combat.player_attack_radius = 1.0;
	config.enemies.emplace("skeleton", stats(30, 5, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();
	fixture.player->set_position(
		MapPosition{ CAVERN_ID, { MAP_SIZE - 2, MAP_SIZE - 2 } });
	fixture.give_selected(SWORD);

	const Enemy *enemy = fixture.first_enemy();
	ASSERT_NE(enemy, nullptr);

	const CombatResult result =
		fixture.combat.player_attack(PLAYER_ID,
					     enemy->position.coordinate);

	EXPECT_TRUE(result.handled);
	EXPECT_FALSE(result.hit);
	EXPECT_EQ(fixture.enemies.find(enemy->id)->health, 30);
}

// Comprueba que matar a un enemigo entregue su recompensa de oro.
TEST(CombatServiceTest, KillingEnemyAwardsGold)
{
	GameConfig config = make_config();
	config.player.weapon_damage = 50;
	config.enemies.emplace("orc",
			       stats(10, 3, 100, 1, 1, 1, 0.0, 1.0, 25));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();
	fixture.give_selected(SWORD);
	fixture.player->set_gold(0);

	const Enemy *enemy = fixture.first_enemy();
	ASSERT_NE(enemy, nullptr);
	ASSERT_EQ(enemy->kind, EnemyKind::Orc);

	const CombatResult result =
		fixture.combat.player_attack(PLAYER_ID,
					     enemy->position.coordinate);

	EXPECT_TRUE(result.handled);
	EXPECT_TRUE(result.hit);
	EXPECT_TRUE(result.target_died);
	EXPECT_EQ(result.gold_reward, 25);
	EXPECT_EQ(fixture.player->get_gold(), 25);
	EXPECT_FALSE(fixture.enemies.find(enemy->id)->alive);
}

// Comprueba que los enemigos dañen al jugador según la configuración y que
// respeten el enfriamiento entre ataques.
TEST(CombatServiceTest, EnemyAttackUsesConfiguredDamageAndCooldown)
{
	GameConfig config = make_config();
	config.enemy_ai.attack_radius = 1.5;
	config.enemy_ai.attack_cooldown_seconds = 1.0;
	config.enemies.emplace("skeleton", stats(100, 12, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();

	const std::vector<EnemyAttackEvent> first =
		fixture.combat.update(std::chrono::duration<double>{ 1.0 });

	ASSERT_EQ(first.size(), 1U);
	EXPECT_EQ(first.front().player_id, PLAYER_ID);
	EXPECT_EQ(first.front().damage, 12);
	EXPECT_FALSE(first.front().player_died);
	EXPECT_EQ(fixture.player->get_health(), 88);

	// Todavía no pasó el enfriamiento configurado.
	EXPECT_TRUE(fixture.combat.update(std::chrono::duration<double>{ 0.2 })
			    .empty());
	EXPECT_EQ(fixture.player->get_health(), 88);

	const std::vector<EnemyAttackEvent> second =
		fixture.combat.update(std::chrono::duration<double>{ 1.0 });

	ASSERT_EQ(second.size(), 1U);
	EXPECT_EQ(fixture.player->get_health(), 76);
}

// Comprueba que un enemigo pueda dejar inconsciente al jugador.
TEST(CombatServiceTest, EnemyAttackCanKillPlayer)
{
	GameConfig config = make_config();
	config.enemy_ai.attack_radius = 1.5;
	config.enemy_ai.attack_cooldown_seconds = 1.0;
	config.enemies.emplace("skeleton", stats(100, 10, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();
	fixture.player->set_vitals(
		Vitals{ .health = 5,
			.max_health = 100,
			.energy = 100,
			.max_energy = 100 });

	const std::vector<EnemyAttackEvent> events =
		fixture.combat.update(std::chrono::duration<double>{ 1.0 });

	ASSERT_EQ(events.size(), 1U);
	EXPECT_TRUE(events.front().player_died);
	EXPECT_EQ(fixture.player->get_health(), 0);
	EXPECT_TRUE(fixture.player->is_unconscious());

	// Un jugador inconsciente ya no recibe más ataques.
	EXPECT_TRUE(fixture.combat.update(std::chrono::duration<double>{ 2.0 })
			    .empty());
}

// Comprueba que un enemigo fuera de su radio de ataque no golpee.
TEST(CombatServiceTest, EnemyAttackRespectsRadius)
{
	GameConfig config = make_config();
	config.enemy_ai.attack_radius = 1.5;
	config.enemies.emplace("skeleton", stats(100, 12, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();

	const std::vector<EnemyAttackEvent> events =
		fixture.combat.update(std::chrono::duration<double>{ 1.0 });

	EXPECT_TRUE(events.empty());
	EXPECT_EQ(fixture.player->get_health(), 100);
}

// Comprueba que un enemigo muerto no pueda atacar.
TEST(CombatServiceTest, DeadEnemyDoesNotAttack)
{
	GameConfig config = make_config();
	config.enemy_ai.attack_radius = 1.5;
	config.enemies.emplace("skeleton", stats(10, 12, 100, 1, 1, 1, 5.0));
	CombatFixture fixture{ config };
	add_zone(*fixture.map(), SpawnZoneType::Monsters);
	fixture.enemies.spawn_enemies();
	fixture.spawn_next_to_player();

	const Enemy *enemy = fixture.first_enemy();
	ASSERT_NE(enemy, nullptr);
	ASSERT_TRUE(fixture.enemies.damage_enemy(enemy->id, 999).target_died);

	const std::vector<EnemyAttackEvent> events =
		fixture.combat.update(std::chrono::duration<double>{ 1.0 });

	EXPECT_TRUE(events.empty());
	EXPECT_EQ(fixture.player->get_health(), 100);
}

