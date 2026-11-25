#include "server/domain/world/map/map_element.h"

#include <gtest/gtest.h>

#include <cmath>

using domain::world::MapElement;

// El tamaño de la caja es dato del mapa, con un mínimo de 1x1.
TEST(MapElementTest, FootprintDefaultsToOneTileAndCanBeSet)
{
	MapElement element;
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 1, 1 }));

	element.footprint = math::Coordinate{ 3, 2 };
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 3, 2 }));

	element.footprint = math::Coordinate{ 0, -1 };
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 1, 1 }));
}

// La distancia se mide al tile más cercano de toda la caja física.
TEST(MapElementTest, DistanceIsMeasuredToTheWholeFootprint)
{
	MapElement element;
	element.position = math::Coordinate{ 2, 2 };
	element.footprint = math::Coordinate{ 3, 3 }; // tiles x 2..4, y 2..4

	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 4, 4 }), 0.0F);
	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 5, 5 }),
			std::sqrt(2.0F));
	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 2, 2 }), 0.0F);
}

// El offset corre la caja respecto del tile de origen del elemento.
TEST(MapElementTest, FootprintOffsetIsApplied)
{
	MapElement element;
	element.position = math::Coordinate{ 2, 2 };
	element.footprint = math::Coordinate{ 2, 2 };
	element.footprint_offset = math::Coordinate{ 2, 0 }; // tiles x 4..5

	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 5, 3 }), 0.0F);
	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 6, 3 }), 1.0F);
}
