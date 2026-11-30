#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/quality.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_player_action.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "tests/protocol/support/socket_test.h"
#include "tests/protocol/support/test_appearance.h"

namespace
{
using Protocol::Server::Message::Characters;
using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::PlayerAction;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerStats;
using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::DTO::ItemSlot;
using Protocol::Server::Message::DTO::PlayerCharacter;
using Protocol::Server::Message::DTO::Stats;

class ServerPlayerMessagesTest : public tests::SocketTest {};
} // namespace

// Comprueba que el Welcome llegue con el id del jugador.
TEST_F(ServerPlayerMessagesTest, WelcomeKeepsPlayerId)
{
	server_protocol.send_message(Welcome{ 513 });
	auto msg = client_protocol.recv_message();
	auto *welcome = dynamic_cast<Welcome *>(msg.get());

	ASSERT_NE(welcome, nullptr);
	EXPECT_EQ(welcome->get_opcode(), Opcode::WELCOME);
	EXPECT_EQ(welcome->get_player_id(), 513);
}

// Comprueba que el inventario llegue con el slot elegido y cada ítem,
// incluidos los slots vacíos.
TEST_F(ServerPlayerMessagesTest, PlayerInventoryKeepsSelectedSlotAndItems)
{
	const std::vector<ItemSlot> inventory = {
		{ "hoe", 1, Quality::BASE },
		{ "", 0, Quality::BASE },
		{ "parsnip", 12, Quality::PERFECT },
	};

	server_protocol.send_message(PlayerInventory{ 2, inventory });
	auto msg = client_protocol.recv_message();
	auto *player_inventory = dynamic_cast<PlayerInventory *>(msg.get());

	ASSERT_NE(player_inventory, nullptr);
	EXPECT_EQ(player_inventory->get_opcode(), Opcode::PLAYER_INVENTORY);
	EXPECT_EQ(player_inventory->get_selected_slot(), 2);
	EXPECT_EQ(player_inventory->get_inventory(), inventory);
}

// Comprueba que las stats lleguen con oro, vida y energía.
TEST_F(ServerPlayerMessagesTest, PlayerStatsKeepsStats)
{
	const Stats stats{ 125000, 40, 100, 220, 270 };

	server_protocol.send_message(PlayerStats{ stats });
	auto msg = client_protocol.recv_message();
	auto *player_stats = dynamic_cast<PlayerStats *>(msg.get());

	ASSERT_NE(player_stats, nullptr);
	EXPECT_EQ(player_stats->get_opcode(), Opcode::PLAYER_STATS);
	EXPECT_EQ(player_stats->get_stats(), stats);
}

// Comprueba que la acción de otro jugador llegue con su id y el ítem usado.
TEST_F(ServerPlayerMessagesTest, PlayerActionKeepsPlayerAndItem)
{
	server_protocol.send_message(PlayerAction{ 4, "watering_can" });
	auto msg = client_protocol.recv_message();
	auto *action = dynamic_cast<PlayerAction *>(msg.get());

	ASSERT_NE(action, nullptr);
	EXPECT_EQ(action->get_opcode(), Opcode::PLAYER_ACTION);
	EXPECT_EQ(action->get_player_id(), 4);
	EXPECT_EQ(action->get_item_id(), "watering_can");
}

// Comprueba que los personajes de la partida lleguen con id y apariencia.
TEST_F(ServerPlayerMessagesTest, CharactersKeepsIdsAndAppearance)
{
	const std::vector<PlayerCharacter> characters = {
		{ 1, tests::make_customized_character("Mel") },
		{ 2, tests::make_customized_character("Lu") },
	};

	server_protocol.send_message(Characters{ characters });
	auto msg = client_protocol.recv_message();
	auto *received = dynamic_cast<Characters *>(msg.get());

	ASSERT_NE(received, nullptr);
	EXPECT_EQ(received->get_opcode(), Opcode::CHARACTERS);
	ASSERT_EQ(received->get_characters().size(), characters.size());
	for (size_t i = 0; i < characters.size(); i++) {
		EXPECT_EQ(received->get_characters()[i].id, characters[i].id);
		tests::expect_same_character(
			received->get_characters()[i].character,
			characters[i].character);
	}
}
