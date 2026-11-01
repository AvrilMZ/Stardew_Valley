#include "server/domain/world/map.h"

#include <gtest/gtest.h>

#include <memory>

#include "server/domain/decoration/bed.h"
#include "server/domain/decoration/chest.h"

using domain::decoration::Bed;
using domain::decoration::Chest;
using domain::world::Map;
using domain::world::MapPosition;

namespace
{
const core::ItemId BED{ "bed" };

std::unique_ptr<Bed> make_bed(const core::PlaceableId id,
			      const core::PlayerId owner)
{
	return std::make_unique<Bed>(id, BED,
				     MapPosition{ core::MapId{ 0 },
						  math::Coordinate{ 1, 1 } },
				     math::Coordinate{ 2, 2 }, owner);
}
} // namespace

TEST(MapPlaceableTest, AddsBedAndAssignsSpawnToPlayer)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };

	EXPECT_EQ(map.placeable_count(), 0U);
	EXPECT_EQ(map.find_bed(core::PlayerId{ 1 }), nullptr);
	EXPECT_FALSE(map.get_spawn_position(core::PlayerId{ 1 }).has_value());

	ASSERT_TRUE(map.add_placeable(
		make_bed(core::PlaceableId{ 1 }, core::PlayerId{ 1 })));
	EXPECT_EQ(map.placeable_count(), 1U);
	ASSERT_NE(map.find_placeable(core::PlaceableId{ 1 }), nullptr);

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

TEST(MapPlaceableTest, RejectsDuplicatePlaceableIds)
{
	Map map{ core::MapId{ 0 }, "Farm", 5, 5 };

	ASSERT_TRUE(map.add_placeable(
		make_bed(core::PlaceableId{ 1 }, core::PlayerId{ 1 })));
	EXPECT_FALSE(map.add_placeable(
		make_bed(core::PlaceableId{ 1 }, core::PlayerId{ 2 })));
	EXPECT_EQ(map.placeable_count(), 1U);
}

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
