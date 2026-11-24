#include "server/domain/capabilities/health.h"

#include <gtest/gtest.h>

using domain::capabilities::Health;

// Los invariantes se aplican al construir, sin setters inválidos.
TEST(HealthTest, ConstructorClampsValues)
{
	Health health{ 150, 100 };

	EXPECT_EQ(health.max(), 100);
	EXPECT_EQ(health.current(), 100);

	Health negative{ -10, -5 };

	EXPECT_EQ(negative.max(), 1);
	EXPECT_EQ(negative.current(), 0);
	EXPECT_TRUE(negative.is_empty());
}

TEST(HealthTest, TakeDamageReturnsAppliedDamageAndNeverGoesBelowZero)
{
	Health health{ 10, 10 };

	EXPECT_EQ(health.take_damage(4), 4);
	EXPECT_EQ(health.current(), 6);
	EXPECT_EQ(health.take_damage(50), 6);
	EXPECT_EQ(health.current(), 0);
	EXPECT_TRUE(health.is_empty());
	EXPECT_EQ(health.take_damage(1), 0);
}

TEST(HealthTest, HealAndRefillRespectTheMaximum)
{
	Health health{ 5, 10 };

	health.heal(8);
	EXPECT_EQ(health.current(), 10);

	EXPECT_EQ(health.take_damage(10), 10);
	health.refill();
	EXPECT_EQ(health.current(), 10);
}

TEST(HealthTest, ChangingMaximumKeepsCurrentInsideTheRange)
{
	Health health{ 20, 20 };

	health.set_max(5);
	EXPECT_EQ(health.current(), 5);
	EXPECT_EQ(health.max(), 5);

	health.set_current(-3);
	EXPECT_EQ(health.current(), 0);
	EXPECT_TRUE(health.is_empty());
}
