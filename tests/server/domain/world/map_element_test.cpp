#include "server/domain/world/map/map_element.h"

#include <gtest/gtest.h>

#include <cmath>

#include "common/config.h"

using domain::world::MapElement;

// El tamaño del sprite se convierte en tiles, con un mínimo de 1x1.
TEST(MapElementTest, FootprintComesFromSpriteSize)
{
	MapElement element;
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 1, 1 }));

	element.tile.sprite_width = 48;
	element.tile.sprite_height = 32;
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 3, 2 }));

	element.tile.sprite_width = 17;
	element.tile.sprite_height = 17;
	EXPECT_EQ(element.footprint_tiles(), (math::Coordinate{ 2, 2 }));
}

// La distancia se mide al tile más cercano de toda la hitbox.
TEST(MapElementTest, DistanceIsMeasuredToTheWholeHitbox)
{
	MapElement element;
	element.position = math::Coordinate{ 2, 2 };
	element.tile.sprite_width = 48; // 3 tiles: x 2..4
	element.tile.sprite_height = 48; // 3 tiles: y 2..4

	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 4, 4 }), 0.0F);
	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 5, 5 }),
			std::sqrt(2.0F));
	EXPECT_FLOAT_EQ(element.distance_to(math::Coordinate{ 2, 2 }), 0.0F);
}
