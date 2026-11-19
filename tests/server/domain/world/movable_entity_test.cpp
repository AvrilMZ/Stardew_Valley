#include "server/domain/world/movement/movable_entity.h"

#include <gtest/gtest.h>

#include "common/config.h"

using domain::world::MapPosition;
using domain::world::MovableEntity;

// La posición en tiles se traduce a unidades al crear la entidad.
TEST(MovableEntityTest, ConvertsTilePositionToUnits)
{
	MovableEntity entity{ MapPosition{ core::MapId{ 1 },
					  math::Coordinate{ 3, 4 } } };

	EXPECT_EQ(entity.get_position().map_id, core::MapId{ 1 });
	EXPECT_EQ(entity.get_position().coordinate, (math::Coordinate{ 3, 4 }));
	EXPECT_EQ(entity.get_units(),
		  (math::Coordinate{ 3 * UNITS_PER_TILE,
				     4 * UNITS_PER_TILE }));
}

// El tile cambia únicamente al llegar por completo a un tile.
TEST(MovableEntityTest, KeepsTileUntilTheStepIsComplete)
{
	MovableEntity entity{ MapPosition{ core::MapId{ 1 },
					  math::Coordinate{ 2, 2 } } };

	entity.set_units(math::Coordinate{ 2 * UNITS_PER_TILE + 8,
					  2 * UNITS_PER_TILE });
	EXPECT_EQ(entity.get_position().coordinate, (math::Coordinate{ 2, 2 }));

	entity.set_units(math::Coordinate{ 3 * UNITS_PER_TILE,
					  2 * UNITS_PER_TILE });
	EXPECT_EQ(entity.get_position().coordinate, (math::Coordinate{ 3, 2 }));
}

// La base comparte dirección y estado de movimiento entre sus derivados.
TEST(MovableEntityTest, StoresMovementState)
{
	MovableEntity entity;

	EXPECT_FALSE(entity.get_movement().is_moving);
	EXPECT_EQ(entity.get_direction(), core::Direction::South);

	entity.set_direction(core::Direction::East);
	entity.set_moving(true);

	EXPECT_TRUE(entity.get_movement().is_moving);
	EXPECT_EQ(entity.get_direction(), core::Direction::East);
}

// Al reposicionar la entidad, las unidades vuelven al inicio del tile.
TEST(MovableEntityTest, ResetsUnitsWhenPositionChanges)
{
	MovableEntity entity{ MapPosition{ core::MapId{ 1 },
					  math::Coordinate{ 2, 2 } } };
	entity.set_units(math::Coordinate{ 2 * UNITS_PER_TILE + 5,
					  2 * UNITS_PER_TILE + 7 });

	entity.set_position(MapPosition{ core::MapId{ 2 },
					 math::Coordinate{ 6, 3 } });

	EXPECT_EQ(entity.get_position().map_id, core::MapId{ 2 });
	EXPECT_EQ(entity.get_position().coordinate, (math::Coordinate{ 6, 3 }));
	EXPECT_EQ(entity.get_units(),
		  (math::Coordinate{ 6 * UNITS_PER_TILE,
				     3 * UNITS_PER_TILE }));
}
