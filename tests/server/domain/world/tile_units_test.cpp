#include "server/domain/world/map/tile_units.h"

#include <gtest/gtest.h>

#include "common/config.h"

using domain::world::TileUnits;
using math::Coordinate;

// Un tile equivale a UNITS_PER_TILE unidades del mundo.
TEST(TileUnitsTest, ConvertsBetweenTilesAndUnits)
{
	EXPECT_EQ(TileUnits::origin(Coordinate{ 3, 4 }),
		  (Coordinate{ 3 * UNITS_PER_TILE, 4 * UNITS_PER_TILE }));
	EXPECT_EQ(TileUnits::first(Coordinate{ 3 * UNITS_PER_TILE + 5,
						4 * UNITS_PER_TILE + 1 }),
		  (Coordinate{ 3, 4 }));
}

// El tile mayoritario cambia al cruzar la mitad del siguiente.
TEST(TileUnitsTest, ContainingTileChangesAtHalfTile)
{
	EXPECT_EQ(TileUnits::containing(Coordinate{ 2 * UNITS_PER_TILE + 7,
						      2 * UNITS_PER_TILE }),
		  (Coordinate{ 2, 2 }));
	EXPECT_EQ(TileUnits::containing(Coordinate{ 2 * UNITS_PER_TILE + 8,
						      2 * UNITS_PER_TILE }),
		  (Coordinate{ 3, 2 }));
}

// Un ente de un tile detenido entre dos toca ambos tiles.
TEST(TileUnitsTest, StraddlingEntityCoversBothTiles)
{
	const Coordinate units{ 1 * UNITS_PER_TILE + 8,
				1 * UNITS_PER_TILE };

	EXPECT_EQ(TileUnits::first(units), (Coordinate{ 1, 1 }));
	EXPECT_EQ(TileUnits::last(units), (Coordinate{ 2, 1 }));
	EXPECT_TRUE(TileUnits::covers(units, Coordinate{ 1, 1 }));
	EXPECT_TRUE(TileUnits::covers(units, Coordinate{ 2, 1 }));
	EXPECT_FALSE(TileUnits::covers(units, Coordinate{ 0, 1 }));
	EXPECT_FALSE(TileUnits::covers(units, Coordinate{ 3, 1 }));
	EXPECT_FALSE(TileUnits::covers(units, Coordinate{ 2, 2 }));
}

// Las áreas que sólo se tocan en un borde no se solapan.
TEST(TileUnitsTest, OverlapRequiresStrictlyLessThanOneTile)
{
	const Coordinate units{ 5, 5 };

	EXPECT_TRUE(TileUnits::overlaps(
		units, Coordinate{ 5 + UNITS_PER_TILE - 1, 5 }));
	EXPECT_FALSE(TileUnits::overlaps(
		units, Coordinate{ 5 + UNITS_PER_TILE, 5 }));
	EXPECT_FALSE(TileUnits::overlaps(
		units, Coordinate{ 5, 5 + UNITS_PER_TILE }));
}

// Comparar tiles con unidades negativas exige división hacia abajo.
TEST(TileUnitsTest, FloorsNegativeCoordinates)
{
	EXPECT_EQ(TileUnits::first(Coordinate{ -1, -UNITS_PER_TILE }),
		  (Coordinate{ -1, -1 }));
	EXPECT_EQ(TileUnits::last(Coordinate{ -1, -UNITS_PER_TILE }),
		  (Coordinate{ 0, -1 }));
	EXPECT_TRUE(TileUnits::covers(Coordinate{ -1, -UNITS_PER_TILE },
					Coordinate{ 0, -1 }));
	EXPECT_TRUE(TileUnits::at_start(Coordinate{ -UNITS_PER_TILE, 0 }));
	EXPECT_FALSE(TileUnits::at_start(Coordinate{ -1, 0 }));
}
