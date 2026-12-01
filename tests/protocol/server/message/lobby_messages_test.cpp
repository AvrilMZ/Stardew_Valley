#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/match_mode.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "common/protocol/server/message/dto/world_summary_dto.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/msg_list_matches.h"
#include "common/protocol/server/message/lobby/msg_list_worlds.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"
#include "tests/protocol/support/socket_test.h"
#include "tests/protocol/support/test_appearance.h"

namespace
{
using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::DTO::MatchSummary;
using Protocol::Server::Message::DTO::WorldSummary;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using Protocol::Server::Message::Lobby::JoinMatchStatus;
using Protocol::Server::Message::Lobby::ListMatches;
using Protocol::Server::Message::Lobby::ListWorlds;
using Protocol::Server::Message::Lobby::LoginResult;
using Protocol::Server::Message::Lobby::LoginStatus;

class ServerLobbyMessagesTest : public tests::SocketTest {};
} // namespace

// Comprueba que el resultado del login llegue con su estado.
TEST_F(ServerLobbyMessagesTest, LoginResultKeepsStatus)
{
	server_protocol.send_message(
		LoginResult{ LoginStatus::ALREADY_CONNECTED });
	auto msg = client_protocol.recv_message();
	auto *result = dynamic_cast<LoginResult *>(msg.get());

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->get_opcode(), Opcode::LOGIN_RESULT);
	EXPECT_EQ(result->get_status(), LoginStatus::ALREADY_CONNECTED);
}

// Comprueba que el resultado de unirse a una partida llegue con su estado.
TEST_F(ServerLobbyMessagesTest, JoinMatchResultKeepsStatus)
{
	server_protocol.send_message(
		JoinMatchResult{ JoinMatchStatus::MATCH_FULL });
	auto msg = client_protocol.recv_message();
	auto *result = dynamic_cast<JoinMatchResult *>(msg.get());

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->get_opcode(), Opcode::JOIN_MATCH_RESULT);
	EXPECT_EQ(result->get_status(), JoinMatchStatus::MATCH_FULL);
}

// Comprueba que la lista de mundos llegue completa y en orden.
TEST_F(ServerLobbyMessagesTest, ListWorldsKeepsWorlds)
{
	const std::vector<WorldSummary> worlds = {
		{ "mundo_1", 1 },
		{ "mundo_4", 4 },
	};

	server_protocol.send_message(ListWorlds{ worlds });
	auto msg = client_protocol.recv_message();
	auto *list = dynamic_cast<ListWorlds *>(msg.get());

	ASSERT_NE(list, nullptr);
	EXPECT_EQ(list->get_opcode(), Opcode::LIST_WORLDS);
	EXPECT_EQ(list->get_worlds(), worlds);
}

// Comprueba que la lista de partidas llegue con id, nombre, modo y personaje.
TEST_F(ServerLobbyMessagesTest, ListMatchesKeepsMatches)
{
	const std::vector<MatchSummary> matches = {
		{ "0", "Granja de Mel", MatchMode::SINGLE_PLAYER,
		  tests::make_customized_character("Mel") },
		{ "7", "Con amigas", MatchMode::MULTIPLAYER,
		  tests::make_customized_character("Sofi") },
	};

	server_protocol.send_message(ListMatches{ matches });
	auto msg = client_protocol.recv_message();
	auto *list = dynamic_cast<ListMatches *>(msg.get());

	ASSERT_NE(list, nullptr);
	EXPECT_EQ(list->get_opcode(), Opcode::LIST_MATCHES);
	ASSERT_EQ(list->get_matches().size(), matches.size());
	for (size_t i = 0; i < matches.size(); i++) {
		const MatchSummary &received = list->get_matches()[i];
		EXPECT_EQ(received.id, matches[i].id);
		EXPECT_EQ(received.name, matches[i].name);
		EXPECT_EQ(received.mode, matches[i].mode);
		tests::expect_same_character(received.character,
					     matches[i].character);
	}
}

// Comprueba que una lista vacía llegue vacía y no rompa el mensaje siguiente.
TEST_F(ServerLobbyMessagesTest, EmptyListDoesNotBreakNextMessage)
{
	server_protocol.send_message(ListMatches{ {} });
	server_protocol.send_message(Welcome{ 3 });
	auto first = client_protocol.recv_message();
	auto second = client_protocol.recv_message();
	auto *list = dynamic_cast<ListMatches *>(first.get());
	auto *welcome = dynamic_cast<Welcome *>(second.get());

	ASSERT_NE(list, nullptr);
	ASSERT_NE(welcome, nullptr);
	EXPECT_TRUE(list->get_matches().empty());
	EXPECT_EQ(welcome->get_player_id(), 3);
}
