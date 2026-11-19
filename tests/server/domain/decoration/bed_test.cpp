#include "server/domain/decoration/bed.h"
#include "tests/server/support/test_character.h"

#include <gtest/gtest.h>

using domain::decoration::Bed;
using domain::player::Player;
using domain::player::Vitals;
using domain::world::MapPosition;

namespace
{
const core::ItemId BED{ "bed" };

MapPosition bed_position()
{
	return MapPosition{ core::MapId{ 3 }, math::Coordinate{ 4, 5 } };
}

MapPosition spawn_position()
{
	return MapPosition{ core::MapId{ 3 }, math::Coordinate{ 5, 5 } };
}
} // namespace

// Comprueba que usar la cama para dormir restaure vitalidades y mueva al spawn asignado.
TEST(BedTest, SleepingRestoresVitalsAndMovesPlayerToTheBedSpawn)
{
	Bed bed{ core::PlaceableId{ 1 }, BED, bed_position(),
		 spawn_position().coordinate };
	bed.assign_owner(core::PlayerId{ 1 });
	Player player{ core::PlayerId{ 1 }, tests::make_character("Player"),
		       bed_position(),
		       Vitals{ .health = 100,
			       .max_health = 200,
			       .energy = 100,
			       .max_energy = 200 } };

	player.take_damage(90);
	(void)player.perform_action(100);

	bed.sleep(player);

	EXPECT_EQ(player.get_health(), 200);
	EXPECT_EQ(player.get_energy(), 200);
	EXPECT_TRUE(player.is_sleeping());
	EXPECT_FALSE(player.is_unconscious());
	EXPECT_EQ(player.get_position(), spawn_position());
}

// Comprueba que un jugador distinto del propietario no pueda usar la cama asignada.
TEST(BedTest, DoesNotLetAnotherPlayerUseTheBed)
{
	Bed bed{ core::PlaceableId{ 1 }, BED, bed_position(),
		 spawn_position().coordinate };
	bed.assign_owner(core::PlayerId{ 1 });
	Player player{ core::PlayerId{ 2 }, tests::make_character("Other"),
		       bed_position() };

	player.take_damage(50);
	bed.sleep(player);

	EXPECT_EQ(player.get_health(), 50);
	EXPECT_FALSE(player.is_sleeping());
	EXPECT_EQ(player.get_position(), bed_position());
}
