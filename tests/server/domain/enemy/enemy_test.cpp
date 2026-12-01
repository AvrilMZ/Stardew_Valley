#include "server/domain/enemy/enemy.h"

#include <gtest/gtest.h>

#include "server/domain/enemy/enemy_stats.h"

using domain::enemy::Enemy;
using domain::enemy::EnemyKind;
using domain::enemy::EnemyStats;
using domain::world::MapPosition;

namespace
{
Enemy make_enemy(const std::int32_t health = 10, const std::int32_t damage = 5)
{
	return Enemy{ core::EnemyId{ 1 }, EnemyKind::Skeleton,
		      MapPosition{ core::MapId{ 1 }, math::Coordinate{ 1, 1 } },
		      EnemyStats{ .health = health, .damage = damage } };
}
} // namespace

// El daño devuelto es el que realmente se aplicó, no el solicitado.
TEST(EnemyTest, TakeDamageReturnsAppliedDamage)
{
	Enemy enemy = make_enemy();

	EXPECT_EQ(enemy.take_damage(4), 4);
	EXPECT_EQ(enemy.get_health(), 6);
	EXPECT_TRUE(enemy.is_alive());
	EXPECT_TRUE(enemy.is_hurt());
}

// La vida se acota a cero y el enemigo muere al agotarse.
TEST(EnemyTest, TakeDamageClampsHealthAndKills)
{
	Enemy enemy = make_enemy(3);

	EXPECT_EQ(enemy.take_damage(8), 3);
	EXPECT_EQ(enemy.get_health(), 0);
	EXPECT_FALSE(enemy.is_alive());
}

// Un enemigo muerto no vuelve a recibir daño.
TEST(EnemyTest, DeadEnemyIgnoresDamage)
{
	Enemy enemy = make_enemy();
	enemy.die(2.0);

	EXPECT_EQ(enemy.take_damage(5), 0);
	EXPECT_EQ(enemy.get_health(), 10);
	EXPECT_TRUE(enemy.is_revive_pending());
	EXPECT_FALSE(enemy.is_hurt());
}

// Cantidades no positivas no producen efecto ni animación.
TEST(EnemyTest, NonPositiveDamageHasNoEffect)
{
	Enemy enemy = make_enemy();

	EXPECT_EQ(enemy.take_damage(0), 0);
	EXPECT_EQ(enemy.take_damage(-5), 0);
	EXPECT_EQ(enemy.get_health(), 10);
	EXPECT_FALSE(enemy.is_hurt());
}

// Revivir devuelve la vida al máximo y limpia el temporizador de muerte.
TEST(EnemyTest, ReviveRestoresHealthAndClearsTimer)
{
	Enemy enemy = make_enemy();
	enemy.die(2.0);

	enemy.revive();

	EXPECT_TRUE(enemy.is_alive());
	EXPECT_EQ(enemy.get_health(), enemy.get_max_health());
	EXPECT_FALSE(enemy.is_revive_pending());
}

// El servicio ya no manipula contadores: tick los avanza y avisa del revive.
TEST(EnemyTest, TickAdvancesTimersAndRevives)
{
	Enemy enemy = make_enemy();
	enemy.die(0.5);

	EXPECT_EQ(enemy.tick(0.2), Enemy::TickResult::Waiting);
	EXPECT_TRUE(enemy.is_revive_pending());

	EXPECT_EQ(enemy.tick(0.3), Enemy::TickResult::Revived);
	EXPECT_TRUE(enemy.is_alive());
	EXPECT_EQ(enemy.get_health(), enemy.get_max_health());
	EXPECT_FALSE(enemy.is_revive_pending());
}

// Las consultas de animación sustituyen a los contadores crudos del DTO.
TEST(EnemyTest, StartAttackAndTickClearAnimationFlags)
{
	Enemy enemy = make_enemy();
	EXPECT_EQ(enemy.take_damage(1), 1);
	enemy.start_attack();

	EXPECT_TRUE(enemy.is_hurt());
	EXPECT_TRUE(enemy.is_attacking());

	EXPECT_EQ(enemy.tick(1.0), Enemy::TickResult::Active);
	EXPECT_FALSE(enemy.is_hurt());
	EXPECT_FALSE(enemy.is_attacking());
}

// El frenesí modifica las estadísticas dentro de la entidad.
TEST(EnemyTest, ApplyFrenzyUpdatesStatsWithinTheEnemy)
{
	Enemy enemy = make_enemy(10, 4);

	enemy.apply_frenzy(2.0, 3.0);

	EXPECT_TRUE(enemy.is_frenzied());
	EXPECT_DOUBLE_EQ(enemy.get_speed_multiplier(), 2.0);
	EXPECT_EQ(enemy.get_damage(), 12);
}

TEST(EnemyTest, ApplyFrenzyNeverLeavesZeroDamage)
{
	Enemy enemy = make_enemy(10, 1);

	enemy.apply_frenzy(1.0, 0.1);

	EXPECT_EQ(enemy.get_damage(), 1);
}
