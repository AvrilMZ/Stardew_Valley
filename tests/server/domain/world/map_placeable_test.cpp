#include "server/domain/world/map.h"

#include <gtest/gtest.h>

#include <memory>

#include "server/domain/decoration/bed.h"
#include "server/domain/decoration/chest.h"
#include "server/domain/world/world.h"
#include "common/map_sheet.h"

using domain::decoration::Bed;
using domain::decoration::Chest;
using domain::world::Map;
using domain::world::MapElement;
using domain::world::MapElementType;
using domain::world::MapPosition;
using domain::world::World;

namespace
{
const core::ItemId BED{ "bed" };

std::unique_ptr<Bed> make_bed(const core::PlaceableId id)
{
	return std::make_unique<Bed>(id, BED,
				     MapPosition{ core::MapId{ 0 },
						  math::Coordinate{ 1, 1 } },
				     math::Coordinate{ 2, 2 });
}
} // namespace

// Comprueba que una cama agregada pueda asignarse a un jugador y definir su spawn.
TEST(MapPlaceableTest, AddsBedAndAssignsSpawnToPlayer)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };

	EXPECT_EQ(map.placeable_count(), 0U);
	EXPECT_EQ(map.find_bed(core::PlayerId{ 1 }), nullptr);
	EXPECT_FALSE(map.get_spawn_position(core::PlayerId{ 1 }).has_value());

	ASSERT_TRUE(map.add_placeable(make_bed(core::PlaceableId{ 1 })));
	EXPECT_EQ(map.placeable_count(), 1U);
	ASSERT_NE(map.find_placeable(core::PlaceableId{ 1 }), nullptr);

	const auto placeables = map.get_all_placeables();
	ASSERT_EQ(placeables.size(), 1U);
	EXPECT_EQ(placeables.front()->get_id(), core::PlaceableId{ 1 });

	ASSERT_TRUE(
		map.assign_bed(core::PlayerId{ 1 }, core::PlaceableId{ 1 }));

	const auto *bed = map.find_bed(core::PlayerId{ 1 });
	ASSERT_NE(bed, nullptr);
	EXPECT_EQ(bed->get_id(), core::PlaceableId{ 1 });
	EXPECT_EQ(bed->get_type(), BED);
	EXPECT_EQ(bed->get_owner(), core::PlayerId{ 1 });

	const auto spawn = map.get_spawn_position(core::PlayerId{ 1 });
	ASSERT_TRUE(spawn.has_value());
	EXPECT_EQ(spawn->x, 2);
	EXPECT_EQ(spawn->y, 2);
}

// Comprueba que los elementos colisionables bloqueen el paso, pero los overlays no.
TEST(MapPlaceableTest, CollidableElementsBlockWalkability)
{
	auto map = std::make_unique<Map>(core::MapId{ 0 }, "Farm", 5, 5);
	for (int y = 0; y < 5; ++y) {
		for (int x = 0; x < 5; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map->set_tile(math::Coordinate{ x, y }, tile);
		}
	}

	map->add_element(MapElement{
		.type = MapElementType::Generic,
		.position = math::Coordinate{ 2, 2 },
		.tile = domain::world::Tile{},
		.collidable = true,
	});
	map->add_element(MapElement{
		.type = MapElementType::Generic,
		.position = math::Coordinate{ 4, 4 },
		.tile = domain::world::Tile{},
		.collidable = false,
	});
	domain::world::Tile overlay{};
	overlay.asset_id = MapSheet::FENCE;
	map->set_overlay(math::Coordinate{ 3, 3 }, overlay);

	EXPECT_EQ(map->get_elements().size(), 2U);
	EXPECT_TRUE(map->is_blocked(math::Coordinate{ 2, 2 }));
	EXPECT_FALSE(map->is_blocked(math::Coordinate{ 4, 4 }));
	EXPECT_FALSE(map->is_walkable(math::Coordinate{ 2, 2 }));
	EXPECT_TRUE(map->is_walkable(math::Coordinate{ 4, 4 }));
	EXPECT_TRUE(map->has_overlay(math::Coordinate{ 3, 3 }));
	EXPECT_TRUE(map->is_walkable(math::Coordinate{ 3, 3 }));

	World world;
	world.add_map(std::move(map));
	EXPECT_FALSE(world.is_walkable(
		MapPosition{ core::MapId{ 0 }, math::Coordinate{ 2, 2 } }));
}

// Comprueba que el tamaño visual no amplíe la colisión y que un portal siga
// siendo transitable cuando coincide con la coordenada de un edificio.
TEST(MapPlaceableTest, PortalsRemainWalkableInsideCollidableElements)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };
	for (int y = 0; y < 5; ++y) {
		for (int x = 0; x < 5; ++x) {
			domain::world::Tile tile{};
			tile.properties.walkable = true;
			map.set_tile(math::Coordinate{ x, y }, tile);
		}
	}

	domain::world::Tile door{};
	door.sprite_width = 48;
	door.sprite_height = 64;
	map.add_element(MapElement{
		.type = MapElementType::Cabin,
		.position = math::Coordinate{ 1, 0 },
		.tile = door,
		.collidable = true,
	});
	map.add_element(MapElement{
		.type = MapElementType::Portal,
		.position = math::Coordinate{ 1, 0 },
		.tile = domain::world::Tile{},
		.collidable = false,
		.target = MapPosition{ core::MapId{ 1 },
				       math::Coordinate{ 0, 0 } },
	});

	EXPECT_TRUE(map.is_blocked(math::Coordinate{ 1, 0 }));
	EXPECT_TRUE(map.is_walkable(math::Coordinate{ 1, 0 }));
	EXPECT_FALSE(map.is_blocked(math::Coordinate{ 2, 1 }));
	EXPECT_TRUE(map.is_walkable(math::Coordinate{ 2, 1 }));
}

// Comprueba que el mapa rechace dos objetos colocables con el mismo identificador.
TEST(MapPlaceableTest, RejectsDuplicatePlaceableIds)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };

	ASSERT_TRUE(map.add_placeable(make_bed(core::PlaceableId{ 1 })));
	EXPECT_FALSE(map.add_placeable(make_bed(core::PlaceableId{ 1 })));
	EXPECT_EQ(map.placeable_count(), 1U);
}

// Comprueba que solo se puedan asignar camas existentes, no cofres ni IDs inexistentes.
TEST(MapPlaceableTest, OnlyBedsCanBeAssignedToPlayers)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };
	auto chest = std::make_unique<Chest>(
		core::PlaceableId{ 2 },
		MapPosition{ core::MapId{ 0 }, math::Coordinate{ 3, 3 } });

	ASSERT_TRUE(map.add_placeable(std::move(chest)));

	EXPECT_FALSE(
		map.assign_bed(core::PlayerId{ 1 }, core::PlaceableId{ 2 }));
	EXPECT_EQ(map.find_bed(core::PlayerId{ 1 }), nullptr);
	EXPECT_FALSE(
		map.assign_bed(core::PlayerId{ 1 }, core::PlaceableId{ 99 }));
}

// La eliminación de una cama también borra su entrada de registro y la asignación del jugador.
TEST(MapPlaceableTest, RemovingBedClearsAssignmentAndAvailableBedIndex)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };
	ASSERT_TRUE(map.add_placeable(make_bed(core::PlaceableId{ 1 })));
	ASSERT_TRUE(
		map.assign_bed(core::PlayerId{ 1 }, core::PlaceableId{ 1 }));

	ASSERT_TRUE(map.remove_placeable(core::PlaceableId{ 1 }));
	EXPECT_EQ(map.bed_count(), 0U);
	EXPECT_EQ(map.find_bed(core::PlayerId{ 1 }), nullptr);
	EXPECT_FALSE(map.assign_available_bed(core::PlayerId{ 2 }));

	ASSERT_TRUE(map.add_placeable(make_bed(core::PlaceableId{ 2 })));
	ASSERT_TRUE(map.assign_available_bed(core::PlayerId{ 2 }));
	EXPECT_EQ(map.find_bed(core::PlayerId{ 2 })->get_id(),
		  core::PlaceableId{ 2 });
}
