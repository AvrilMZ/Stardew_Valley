#include <gtest/gtest.h>

#include <memory>

#include "common/customization/character.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/client/message/lobby/msg_list_matches.h"
#include "common/protocol/client/message/lobby/msg_list_worlds.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/client/message/lobby/msg_resume_match.h"
#include "tests/protocol/support/socket_test.h"
#include "tests/protocol/support/test_appearance.h"

namespace
{
using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Client::Message::Lobby::ListMatches;
using Protocol::Client::Message::Lobby::ListWorlds;
using Protocol::Client::Message::Lobby::Login;
using Protocol::Client::Message::Lobby::ResumeMatch;

class ClientLobbyMessagesTest : public tests::SocketTest {};
} // namespace

// Comprueba que el login llegue al server con el username.
TEST_F(ClientLobbyMessagesTest, LoginKeepsUsername)
{
	client_protocol.send_message(Login{ "mel" });
	auto msg = server_protocol.recv_message();
	auto *login = dynamic_cast<Login *>(msg.get());

	ASSERT_NE(login, nullptr);
	EXPECT_EQ(login->get_opcode(), Opcode::LOGIN);
	EXPECT_EQ(login->get_username(), "mel");
}

// Comprueba que crear partida llegue con nombre, mundo y personaje completo.
TEST_F(ClientLobbyMessagesTest, CreateMatchKeepsNameWorldAndCharacter)
{
	const Customization::Character character =
		tests::make_customized_character("Mel");

	client_protocol.send_message(
		CreateMatch{ "Granja", "mundo_1", character });
	auto msg = server_protocol.recv_message();
	auto *create = dynamic_cast<CreateMatch *>(msg.get());

	ASSERT_NE(create, nullptr);
	EXPECT_EQ(create->get_opcode(), Opcode::CREATE_MATCH);
	EXPECT_EQ(create->get_name(), "Granja");
	EXPECT_EQ(create->get_world_name(), "mundo_1");
	tests::expect_same_character(create->get_character(), character);
}

// Comprueba que unirse a partida llegue con el código y el personaje.
TEST_F(ClientLobbyMessagesTest, JoinMatchKeepsCodeAndCharacter)
{
	const Customization::Character character =
		tests::make_customized_character("Sofi");

	client_protocol.send_message(JoinMatch{ "AB12", character });
	auto msg = server_protocol.recv_message();
	auto *join = dynamic_cast<JoinMatch *>(msg.get());

	ASSERT_NE(join, nullptr);
	EXPECT_EQ(join->get_opcode(), Opcode::JOIN_MATCH);
	EXPECT_EQ(join->get_code(), "AB12");
	tests::expect_same_character(join->get_character(), character);
}

// Comprueba que retomar partida llegue con el id de la partida.
TEST_F(ClientLobbyMessagesTest, ResumeMatchKeepsMatchId)
{
	client_protocol.send_message(ResumeMatch{ "3" });
	auto msg = server_protocol.recv_message();
	auto *resume = dynamic_cast<ResumeMatch *>(msg.get());

	ASSERT_NE(resume, nullptr);
	EXPECT_EQ(resume->get_opcode(), Opcode::RESUME_MATCH);
	EXPECT_EQ(resume->get_match_id(), "3");
}

// Comprueba que pedir la lista de mundos llegue con su opcode.
TEST_F(ClientLobbyMessagesTest, ListWorldsKeepsOpcode)
{
	client_protocol.send_message(ListWorlds{});
	auto msg = server_protocol.recv_message();
	auto *list = dynamic_cast<ListWorlds *>(msg.get());

	ASSERT_NE(list, nullptr);
	EXPECT_EQ(list->get_opcode(), Opcode::LIST_WORLDS);
}

// Comprueba que pedir la lista de partidas llegue con su opcode.
TEST_F(ClientLobbyMessagesTest, ListMatchesKeepsOpcode)
{
	client_protocol.send_message(ListMatches{});
	auto msg = server_protocol.recv_message();
	auto *list = dynamic_cast<ListMatches *>(msg.get());

	ASSERT_NE(list, nullptr);
	EXPECT_EQ(list->get_opcode(), Opcode::LIST_MATCHES);
}
