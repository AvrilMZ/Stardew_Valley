#include "server/domain/player/player.h"
#include "tests/server/support/test_character.h"

#include <gtest/gtest.h>

using domain::player::Player;
using domain::player::Vitals;

namespace
{
Player make_player(const Vitals vitals = {})
{
	return Player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       domain::world::MapPosition{}, vitals };
}
} // namespace

// Comprueba que un jugador nuevo comience con sus valores máximos de salud y energía.
TEST(PlayerVitalsTest, StartsWithFullHealthAndEnergy)
{
	const Player player = make_player();

	EXPECT_EQ(player.get_health(), 100);
	EXPECT_EQ(player.get_max_health(), 100);
	EXPECT_EQ(player.get_energy(), 100);
	EXPECT_EQ(player.get_max_energy(), 100);
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_TRUE(player.can_act());
}

// Comprueba que ejecutar acciones reduzca la energía del jugador.
TEST(PlayerVitalsTest, ActionsConsumeEnergy)
{
	Player player = make_player();

	EXPECT_TRUE(player.perform_action(30));
	EXPECT_EQ(player.get_energy(), 70);
	EXPECT_TRUE(player.perform_action(40));
	EXPECT_EQ(player.get_energy(), 30);
}

// Comprueba que la velocidad se reduzca a la mitad al llegar al umbral de energía baja.
TEST(PlayerVitalsTest, LowEnergyHalvesMovementSpeedAtTenPercent)
{
	Player player = make_player();

	player.set_vitals(Vitals{ .health = 100,
				  .max_health = 100,
				  .energy = 11,
				  .max_energy = 100 });
	EXPECT_DOUBLE_EQ(player.get_speed_multiplier(), 1.0);

	player.set_vitals(Vitals{ .health = 100,
				  .max_health = 100,
				  .energy = 10,
				  .max_energy = 100 });
	EXPECT_DOUBLE_EQ(player.get_speed_multiplier(), 0.5);
}

// Comprueba que los umbrales de vitalidad se calculen desde los máximos configurados.
TEST(PlayerVitalsTest, ThresholdsUseTheConfiguredMaximums)
{
	Player player = make_player(Vitals{ .health = 200,
					    .max_health = 200,
					    .energy = 200,
					    .max_energy = 200 });

	player.set_vitals(Vitals{ .health = 200,
				  .max_health = 200,
				  .energy = 21,
				  .max_energy = 200 });
	EXPECT_DOUBLE_EQ(player.get_speed_multiplier(), 1.0);

	player.set_vitals(Vitals{ .health = 200,
				  .max_health = 200,
				  .energy = 20,
				  .max_energy = 200 });
	EXPECT_DOUBLE_EQ(player.get_speed_multiplier(), 0.5);

	player.set_vitals(Vitals{ .health = 41,
				  .max_health = 200,
				  .energy = 200,
				  .max_energy = 200 });
	EXPECT_DOUBLE_EQ(player.get_effectiveness_multiplier(), 1.0);

	player.set_vitals(Vitals{ .health = 40,
				  .max_health = 200,
				  .energy = 200,
				  .max_energy = 200 });
	EXPECT_DOUBLE_EQ(player.get_effectiveness_multiplier(), 0.5);
}

// Comprueba que agotar la energía deje inconsciente al jugador.
TEST(PlayerVitalsTest, RunningOutOfEnergyMakesThePlayerUnconscious)
{
	Player player = make_player();

	EXPECT_TRUE(player.perform_action(100));
	EXPECT_EQ(player.get_energy(), 0);
	EXPECT_TRUE(player.is_unconscious());
	EXPECT_FALSE(player.can_act());
	EXPECT_FALSE(player.perform_action(1));
}

// Comprueba que la salud baja reduzca a la mitad la efectividad del jugador.
TEST(PlayerVitalsTest, LowHealthHalvesEffectivenessAtTwentyPercent)
{
	Player player = make_player();

	player.set_vitals(Vitals{ .health = 21,
				  .max_health = 100,
				  .energy = 100,
				  .max_energy = 100 });
	EXPECT_DOUBLE_EQ(player.get_effectiveness_multiplier(), 1.0);
	EXPECT_EQ(player.effective_value(10), 10);

	player.set_vitals(Vitals{ .health = 20,
				  .max_health = 100,
				  .energy = 100,
				  .max_energy = 100 });
	EXPECT_DOUBLE_EQ(player.get_effectiveness_multiplier(), 0.5);
	EXPECT_EQ(player.effective_value(10), 5);
}

// Comprueba que recibir daño letal deje inconsciente al jugador.
TEST(PlayerVitalsTest, LethalDamageMakesThePlayerUnconscious)
{
	Player player = make_player();

	player.take_damage(80);
	EXPECT_EQ(player.get_health(), 20);
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_DOUBLE_EQ(player.get_effectiveness_multiplier(), 0.5);

	player.take_damage(25);
	EXPECT_EQ(player.get_health(), 0);
	EXPECT_TRUE(player.is_unconscious());
	EXPECT_FALSE(player.can_act());
}

// Comprueba que dormir recupere por completo la salud y la energía.
TEST(PlayerVitalsTest, SleepingRestoresFullHealthAndEnergy)
{
	Player player = make_player();

	player.take_damage(70);
	(void)player.perform_action(80);
	ASSERT_TRUE(player.can_act());

	player.sleep();

	EXPECT_EQ(player.get_health(), player.get_max_health());
	EXPECT_EQ(player.get_energy(), player.get_max_energy());
	EXPECT_TRUE(player.is_sleeping());
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_FALSE(player.can_act());
	EXPECT_FALSE(player.perform_action(1));
}

// Comprueba que despertarse después de dormir conserve las vitalidades recuperadas.
TEST(PlayerVitalsTest, WakingAfterSleepingKeepsFullVitals)
{
	Player player = make_player(Vitals{ .health = 100,
					    .max_health = 200,
					    .energy = 100,
					    .max_energy = 200 });

	player.sleep();
	player.wake_up(true);

	EXPECT_EQ(player.get_health(), 200);
	EXPECT_EQ(player.get_energy(), 200);
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_TRUE(player.can_act());
}

// Comprueba que despertar sin haber dormido deje las vitalidades a la mitad.
TEST(PlayerVitalsTest, WakingWithoutSleepingStartsWithHalfVitals)
{
	Player player = make_player(Vitals{ .health = 100,
					    .max_health = 200,
					    .energy = 100,
					    .max_energy = 200 });

	player.take_damage(200);
	ASSERT_TRUE(player.is_unconscious());

	player.wake_up(false);

	EXPECT_EQ(player.get_health(), 100);
	EXPECT_EQ(player.get_energy(), 100);
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_TRUE(player.can_act());
}

// Comprueba que asignar vitalidades limite los valores a cero y a sus máximos.
TEST(PlayerVitalsTest, SetVitalsKeepsValuesInsideTheirMaximums)
{
	Player player = make_player();

	player.set_vitals(Vitals{ .health = 500,
				  .max_health = 200,
				  .energy = -10,
				  .max_energy = 150 });

	EXPECT_EQ(player.get_health(), 200);
	EXPECT_EQ(player.get_energy(), 0);
	EXPECT_TRUE(player.is_unconscious());
}
