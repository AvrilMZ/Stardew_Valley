#include "lobby_handler.h"

#include <memory>
#include <stdexcept>

#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/client/message/lobby/msg_list_matches.h"
#include "common/protocol/client/message/lobby/msg_list_worlds.h"
#include "common/protocol/client/message/lobby/msg_resume_match.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/msg_list_matches.h"
#include "common/protocol/server/message/lobby/msg_list_worlds.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"
#include "common/protocol/server/opcode.h"

using Protocol::Server::Message::Opcode;
using Protocol::Client::Message::Lobby::Login;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Client::Message::Lobby::ListMatches;
using Protocol::Client::Message::Lobby::ListWorlds;
using Protocol::Client::Message::Lobby::ResumeMatch;
using Protocol::Server::Message::Lobby::LoginResult;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using ListMatchesResponse = Protocol::Server::Message::Lobby::ListMatches;
using ListWorldsResponse = Protocol::Server::Message::Lobby::ListWorlds;

LobbyHandler::LobbyHandler(ClientProtocol &protocol)
	: protocol(protocol)
{
}

LobbyHandler::LoginStatus LobbyHandler::login(const std::string &username)
{
	protocol.send_message(Login(username));
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::LOGIN_RESULT);
	return static_cast<const LoginResult &>(*msg).get_status();
}

LobbyHandler::JoinMatchStatus
LobbyHandler::create(const std::string &match_name,
		     const std::string &world_name,
		     const Customization::Character &character)
{
	protocol.send_message(CreateMatch(match_name, world_name, character));
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::JOIN_MATCH_RESULT);
	return static_cast<const JoinMatchResult &>(*msg).get_status();
}

LobbyHandler::JoinMatchStatus
LobbyHandler::join(const std::string &code,
		   const Customization::Character &character)
{
	protocol.send_message(JoinMatch(code, character));
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::JOIN_MATCH_RESULT);
	return static_cast<const JoinMatchResult &>(*msg).get_status();
}

std::vector<LobbyHandler::MatchSummary> LobbyHandler::list_matches()
{
	protocol.send_message(ListMatches());
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::LIST_MATCHES);
	return static_cast<const ListMatchesResponse &>(*msg).get_matches();
}

std::vector<LobbyHandler::WorldSummary> LobbyHandler::list_worlds()
{
	protocol.send_message(ListWorlds());
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::LIST_WORLDS);
	return static_cast<const ListWorldsResponse &>(*msg).get_worlds();
}

LobbyHandler::JoinMatchStatus LobbyHandler::resume(const std::string &match_id)
{
	protocol.send_message(ResumeMatch(match_id));
	const std::unique_ptr<ServerMsg> msg =
		recv_expected(Opcode::JOIN_MATCH_RESULT);
	return static_cast<const JoinMatchResult &>(*msg).get_status();
}

std::unique_ptr<LobbyHandler::ServerMsg>
LobbyHandler::recv_expected(const Opcode expected)
{
	std::unique_ptr<ClientProtocol::ServerMsg> msg =
		protocol.recv_message();
	if (msg->get_opcode() != expected) {
		throw std::runtime_error("Unexpected server response in lobby");
	}
	return msg;
}
