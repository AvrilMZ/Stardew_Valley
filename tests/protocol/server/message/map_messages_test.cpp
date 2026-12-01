#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/map/map_type.h"
#include "common/map/point_of_interest_kind.h"
#include "common/math/coordinate.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_player_locations.h"
#include "common/protocol/server/message/msg_world_overview.h"
#include "tests/protocol/support/socket_test.h"

namespace
{
using Protocol::Server::Message::DungeonChests;
using Protocol::Server::Message::MapLayout;
using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::PlayerLocations;
using Protocol::Server::Message::WorldOverview;
using Protocol::Server::Message::DTO::DungeonChestState;
using Protocol::Server::Message::DTO::MapElementTile;
using Protocol::Server::Message::DTO::MapInfo;
using Protocol::Server::Message::DTO::MapTile;
using Protocol::Server::Message::DTO::PlayerLocation;
using Protocol::Server::Message::DTO::PointOfInterest;

class ServerMapMessagesTest : public tests::SocketTest {};
} // namespace

// ---------------------------------------------------- Mapa actual

// Comprueba que el layout llegue con tamaño, tiles, overlays y elementos.
TEST_F(ServerMapMessagesTest, MapLayoutKeepsTilesOverlaysAndElements)
{
	const std::vector<MapTile> tiles = {
		{ math::Coordinate{ 0, 0 }, 1, 0, 0, 16, 16, "" },
		{ math::Coordinate{ 1, 0 }, 1, 16, 0, 16, 16, "" },
	};
	const std::vector<MapTile> overlays = {
		{ math::Coordinate{ 1, 0 }, 2, 32, 48, 16, 16, "" },
	};
	const std::vector<MapElementTile> elements = {
		{ { math::Coordinate{ 5, 6 }, 3, 0, 0, 32, 48, "chest" },
		  2,
		  1,
		  0,
		  1 },
	};

	server_protocol.send_message(
		MapLayout{ 80, 65, tiles, overlays, elements });
	auto msg = client_protocol.recv_message();
	auto *layout = dynamic_cast<MapLayout *>(msg.get());

	ASSERT_NE(layout, nullptr);
	EXPECT_EQ(layout->get_opcode(), Opcode::MAP);
	EXPECT_EQ(layout->get_width(), 80u);
	EXPECT_EQ(layout->get_height(), 65u);
	EXPECT_EQ(layout->get_tiles(), tiles);
	EXPECT_EQ(layout->get_overlays(), overlays);
	EXPECT_EQ(layout->get_elements(), elements);
}

// Comprueba que los cofres de la mazmorra lleguen con posición y si se abrieron.
TEST_F(ServerMapMessagesTest, DungeonChestsKeepsChests)
{
	const std::vector<DungeonChestState> chests = {
		{ math::Coordinate{ 10, 3 }, false },
		{ math::Coordinate{ 15, 8 }, true },
	};

	server_protocol.send_message(DungeonChests{ chests });
	auto msg = client_protocol.recv_message();
	auto *dungeon_chests = dynamic_cast<DungeonChests *>(msg.get());

	ASSERT_NE(dungeon_chests, nullptr);
	EXPECT_EQ(dungeon_chests->get_opcode(), Opcode::DUNGEON_CHESTS);
	EXPECT_EQ(dungeon_chests->get_chests(), chests);
}

// --------------------------------------------------- Mapa general

// Comprueba que el mapa general llegue con los mapas y los puntos de interés.
TEST_F(ServerMapMessagesTest, WorldOverviewKeepsMapsAndPoints)
{
	const std::vector<MapInfo> maps = {
		{ 0, MapType::Farm, 0, 80, 65 },
		{ 5, MapType::Cavern, 3, 40, 40 },
	};
	const std::vector<PointOfInterest> points = {
		{ PointOfInterestKind::Merchant, 1, math::Coordinate{ 20, 30 },
		  "Pierre" },
		{ PointOfInterestKind::Cabin, 0, math::Coordinate{ 4, 4 }, "" },
	};

	server_protocol.send_message(WorldOverview{ maps, points });
	auto msg = client_protocol.recv_message();
	auto *overview = dynamic_cast<WorldOverview *>(msg.get());

	ASSERT_NE(overview, nullptr);
	EXPECT_EQ(overview->get_opcode(), Opcode::WORLD_OVERVIEW);
	EXPECT_EQ(overview->get_maps(), maps);
	EXPECT_EQ(overview->get_points(), points);
}

// Comprueba que las ubicaciones de los jugadores lleguen con mapa y posición.
TEST_F(ServerMapMessagesTest, PlayerLocationsKeepsLocations)
{
	const std::vector<PlayerLocation> locations = {
		{ 1, 0, math::Coordinate{ 640, 320 } },
		{ 2, 5, math::Coordinate{ 16, 16 } },
	};

	server_protocol.send_message(PlayerLocations{ locations });
	auto msg = client_protocol.recv_message();
	auto *player_locations = dynamic_cast<PlayerLocations *>(msg.get());

	ASSERT_NE(player_locations, nullptr);
	EXPECT_EQ(player_locations->get_opcode(), Opcode::PLAYER_LOCATIONS);
	EXPECT_EQ(player_locations->get_locations(), locations);
}
