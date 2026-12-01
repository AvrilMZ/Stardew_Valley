#include "common/protocol/server/message/msg_world_snapshot.h"

#include <gtest/gtest.h>

#include <memory>
#include <utility>
#include <vector>

#include "common/direction.h"
#include "common/enemy_kind.h"
#include "common/flame_type.h"
#include "common/trap_type.h"
#include "common/math/coordinate.h"
#include "common/protocol/server/opcode.h"
#include "tests/protocol/support/socket_test.h"

namespace
{
using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::DTO::AnimalState;
using Protocol::Server::Message::DTO::EnemyState;
using Protocol::Server::Message::DTO::GameTime;
using Protocol::Server::Message::DTO::MineralTile;
using Protocol::Server::Message::DTO::PlayerState;
using Protocol::Server::Message::DTO::TilledTile;
using Protocol::Server::Message::DTO::TrapState;

const GameTime TIME{ 28, 18, 50 };

// Arma un snapshot con un solo tipo de dato cargado y el resto vacío, para
// que cada test pruebe una sola lista.
WorldSnapshot
make_snapshot(std::vector<PlayerState> players, std::vector<EnemyState> enemies,
	      std::vector<AnimalState> animals, std::vector<TilledTile> tilled,
	      std::vector<MineralTile> minerals, std::vector<TrapState> traps)
{
	return WorldSnapshot{ TIME,
			      std::move(players),
			      std::move(enemies),
			      std::move(animals),
			      std::move(tilled),
			      std::move(minerals),
			      std::move(traps) };
}

class WorldSnapshotTest : public tests::SocketTest {};
} // namespace

// Comprueba que la hora del juego llegue con día, hora y minuto.
TEST_F(WorldSnapshotTest, KeepsGameTime)
{
	server_protocol.send_message(make_snapshot({}, {}, {}, {}, {}, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_opcode(), Opcode::WORLD_SNAPSHOT);
	EXPECT_EQ(snapshot->get_game_time(), TIME);
	EXPECT_TRUE(snapshot->get_players().empty());
	EXPECT_TRUE(snapshot->get_enemies().empty());
}

// Comprueba que los jugadores lleguen con posición, dirección y si caminan.
TEST_F(WorldSnapshotTest, KeepsPlayers)
{
	const std::vector<PlayerState> players = {
		{ 1, math::Coordinate{ 100, 200 }, common::Direction::UP,
		  true },
		{ 2, math::Coordinate{ 0, 0 }, common::Direction::RIGHT,
		  false },
	};

	server_protocol.send_message(
		make_snapshot(players, {}, {}, {}, {}, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_players(), players);
}

// Comprueba que los enemigos lleguen con todos sus flags de animación.
TEST_F(WorldSnapshotTest, KeepsEnemies)
{
	const std::vector<EnemyState> enemies = {
		{ 9, math::Coordinate{ 40, 50 }, common::Direction::LEFT, 30,
		  80, EnemyKind::VampireFemale, FlameType::Blue, false, false,
		  true, false, true, math::Coordinate{ 41, 50 } },
		{ 10, math::Coordinate{ 1, 2 }, common::Direction::DOWN, 80, 80,
		  EnemyKind::Skeleton, FlameType::None, true, true, false, true,
		  false, math::Coordinate{} },
	};

	server_protocol.send_message(
		make_snapshot({}, enemies, {}, {}, {}, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_enemies(), enemies);
}

// Comprueba que los animales lleguen con especie, posición y si están listos.
TEST_F(WorldSnapshotTest, KeepsAnimals)
{
	const std::vector<AnimalState> animals = {
		{ "chicken", math::Coordinate{ 7, 8 }, common::Direction::DOWN,
		  false, true },
		{ "cow", math::Coordinate{ 9, 8 }, common::Direction::LEFT,
		  true, false },
	};

	server_protocol.send_message(
		make_snapshot({}, {}, animals, {}, {}, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_animals(), animals);
}

// Comprueba que los tiles cavados lleguen con cultivo, etapa y riego, también
// los cavados sin cultivo (crop_id vacío).
TEST_F(WorldSnapshotTest, KeepsTilledTiles)
{
	const std::vector<TilledTile> tilled = {
		{ math::Coordinate{ 3, 4 }, "parsnip", 2, true, false },
		{ math::Coordinate{ 5, 4 }, "", 0, false, true },
	};

	server_protocol.send_message(make_snapshot({}, {}, {}, tilled, {}, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_tilled_tiles(), tilled);
}

// Comprueba que los minerales lleguen con posición y tipo.
TEST_F(WorldSnapshotTest, KeepsMinerals)
{
	const std::vector<MineralTile> minerals = {
		{ math::Coordinate{ 10, 11 }, "copper" },
		{ math::Coordinate{ 12, 11 }, "stone" },
	};

	server_protocol.send_message(
		make_snapshot({}, {}, {}, {}, minerals, {}));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_mineral_tiles(), minerals);
}

// Comprueba que las trampas lleguen con tipo, si están activas y dirección.
TEST_F(WorldSnapshotTest, KeepsTraps)
{
	const std::vector<TrapState> traps = {
		{ math::Coordinate{ 2, 2 }, TrapType::WallFlamethrower, true,
		  common::Direction::LEFT },
		{ math::Coordinate{ 4, 2 }, TrapType::FloorSpikes, false,
		  common::Direction::DOWN },
	};

	server_protocol.send_message(make_snapshot({}, {}, {}, {}, {}, traps));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_traps(), traps);
}

// Comprueba que con todas las listas cargadas a la vez no se mezclen entre sí.
TEST_F(WorldSnapshotTest, KeepsEveryListTogether)
{
	const std::vector<PlayerState> players = {
		{ 1, math::Coordinate{ 100, 200 }, common::Direction::UP,
		  true },
	};
	const std::vector<EnemyState> enemies = {
		{ 9, math::Coordinate{ 40, 50 }, common::Direction::LEFT, 30,
		  80, EnemyKind::Orc, FlameType::Green, true, false, false,
		  false, false, math::Coordinate{} },
	};
	const std::vector<AnimalState> animals = {
		{ "cow", math::Coordinate{ 7, 8 }, common::Direction::DOWN,
		  false, true },
	};
	const std::vector<TilledTile> tilled = {
		{ math::Coordinate{ 3, 4 }, "parsnip", 2, true, false },
	};
	const std::vector<MineralTile> minerals = {
		{ math::Coordinate{ 10, 11 }, "copper" },
	};
	const std::vector<TrapState> traps = {
		{ math::Coordinate{ 2, 2 }, TrapType::FloorSpikes, true,
		  common::Direction::UP },
	};

	server_protocol.send_message(make_snapshot(players, enemies, animals,
						   tilled, minerals, traps));
	auto msg = client_protocol.recv_message();
	auto *snapshot = dynamic_cast<WorldSnapshot *>(msg.get());

	ASSERT_NE(snapshot, nullptr);
	EXPECT_EQ(snapshot->get_game_time(), TIME);
	EXPECT_EQ(snapshot->get_players(), players);
	EXPECT_EQ(snapshot->get_enemies(), enemies);
	EXPECT_EQ(snapshot->get_animals(), animals);
	EXPECT_EQ(snapshot->get_tilled_tiles(), tilled);
	EXPECT_EQ(snapshot->get_mineral_tiles(), minerals);
	EXPECT_EQ(snapshot->get_traps(), traps);
}
