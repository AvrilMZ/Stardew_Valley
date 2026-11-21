#include "lobby_handler.h"

#include <memory>
#include <string>
#include <vector>

#define MAX_USERNAME_LENGTH 10 // TODO: mover constante a toml

#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/client/message/lobby/msg_resume_match.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/msg_list_matches.h"
#include "common/protocol/server/message/lobby/msg_list_worlds.h"
#include "common/protocol/server/message/lobby/login_status.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"
#include "server/core/types.h"

using Protocol::Client::Message::Lobby::Login;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Client::Message::Lobby::ResumeMatch;
using Protocol::Server::Message::Lobby::JoinMatchStatus;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using Protocol::Server::Message::Lobby::ListMatches;
using Protocol::Server::Message::Lobby::ListWorlds;
using Protocol::Server::Message::Lobby::LoginStatus;
using Protocol::Server::Message::Lobby::LoginResult;

namespace infrastructure::lobby
{

LobbyHandler::LobbyHandler(
	infrastructure::game::MatchesMonitor &matches_monitor,
	UsersMonitor &users_monitor,
	const infrastructure::net::PlayerHandle &player_handle)
	: matches(matches_monitor)
	, users(users_monitor)
	, player(player_handle)
	, handlers{
		{ Opcode::LOGIN,
		  [this](const ClientMsg &msg) { return handle_login(msg); } },
		{ Opcode::CREATE_MATCH,
		  [this](const ClientMsg &msg) { return handle_create(msg); } },
		{ Opcode::JOIN_MATCH,
		  [this](const ClientMsg &msg) { return handle_join(msg); } },
		{ Opcode::LIST_MATCHES,
		  [this](const ClientMsg &) { return handle_list_matches(); } },
		{ Opcode::LIST_WORLDS,
		  [this](const ClientMsg &) { return handle_list_worlds(); } },
		{ Opcode::RESUME_MATCH,
		  [this](const ClientMsg &msg) { return handle_resume(msg); } },
	}
{
}

void LobbyHandler::register_user_disconnection()
{
	if (username_.has_value()) {
		users.register_disconnection(username_.value());
	}
}

LobbyHandler::MatchHandle LobbyHandler::handle_message(const ClientMsg &msg)
{
	auto it = handlers.find(msg.get_opcode());
	if (it == handlers.end()) {
		return MatchHandle{};
	}
	return it->second(msg);
}

LobbyHandler::MatchHandle LobbyHandler::handle_login(const ClientMsg &msg)
{
	if (!username_.has_value()) {
		const auto *login_msg = dynamic_cast<const Login *>(&msg);
		if (login_msg == nullptr) {
			return MatchHandle{};
		}
		login(login_msg->get_username());
	}
	return MatchHandle{};
}

LobbyHandler::MatchHandle LobbyHandler::handle_create(const ClientMsg &msg)
{
	if (!username_.has_value()) {
		return MatchHandle{};
	}
	const auto *create_msg = dynamic_cast<const CreateMatch *>(&msg);
	if (create_msg == nullptr) {
		return MatchHandle{};
	}
	return create(create_msg->get_name(), create_msg->get_world_name(),
		      create_msg->get_character());
}

LobbyHandler::MatchHandle LobbyHandler::handle_join(const ClientMsg &msg)
{
	if (!username_.has_value()) {
		return MatchHandle{};
	}
	const auto *join_msg = dynamic_cast<const JoinMatch *>(&msg);
	if (join_msg == nullptr) {
		return MatchHandle{};
	}
	return join(core::MatchId{ join_msg->get_code() },
		    join_msg->get_character());
}

LobbyHandler::MatchHandle LobbyHandler::handle_list_matches()
{
	if (username_.has_value()) {
		list_matches();
	}
	return MatchHandle{};
}

LobbyHandler::MatchHandle LobbyHandler::handle_list_worlds()
{
	if (username_.has_value()) {
		list_worlds();
	}
	return MatchHandle{};
}

LobbyHandler::MatchHandle LobbyHandler::handle_resume(const ClientMsg &msg)
{
	if (!username_.has_value()) {
		return MatchHandle{};
	}
	const auto *resume_msg = dynamic_cast<const ResumeMatch *>(&msg);
	if (resume_msg == nullptr) {
		return MatchHandle{};
	}
	return resume(core::MatchId{ resume_msg->get_match_id() });
}

void LobbyHandler::login(const std::string &username)
{
	if (username.empty() || username.size() > MAX_USERNAME_LENGTH) {
		player.sender_queue.push(std::make_shared<LoginResult>(
			LoginStatus::INVALID_USERNAME));
		return;
	}
	try {
		users.register_connection(username);
		username_ = username;
		player.sender_queue.push(
			std::make_shared<LoginResult>(LoginStatus::OK));
	} catch (const UserAlreadyConnected &) {
		player.sender_queue.push(std::make_shared<LoginResult>(
			LoginStatus::ALREADY_CONNECTED));
	}
}

LobbyHandler::MatchHandle
LobbyHandler::create(const std::string &match_name,
		     const std::string &world_name,
		     const Customization::Character &character)
{
	try {
		MatchHandle handle = matches.create_and_join(match_name,
							     world_name,
							     username_.value(),
							     character, player);
		player.sender_queue.push(
			std::make_shared<JoinMatchResult>(JoinMatchStatus::OK));
		return handle;
	} catch (const infrastructure::game::WorldNotFound &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::WORLD_NOT_FOUND));
	}
	return MatchHandle{};
}

LobbyHandler::MatchHandle
LobbyHandler::join(core::MatchId match_id,
		   const Customization::Character &character)
{
	try {
		MatchHandle handle = matches.join(match_id, username_.value(),
						  character, player);
		player.sender_queue.push(
			std::make_shared<JoinMatchResult>(JoinMatchStatus::OK));
		return handle;
	} catch (const infrastructure::game::MatchNotFound &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::MATCH_NOT_FOUND));
	} catch (const infrastructure::game::MatchFull &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::MATCH_FULL));
	} catch (const infrastructure::game::PlayerNameTaken &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::PLAYER_NAME_TAKEN));
	} catch (const infrastructure::game::AlreadyMember &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::ALREADY_MEMBER));
	}
	return MatchHandle{};
}

void LobbyHandler::list_matches()
{
	std::vector<MatchSummary> matches_list;
	for (const auto &match : matches.list_matches(username_.value())) {
		// cppcheck-suppress useStlAlgorithm
		matches_list.push_back(
			MatchSummary{ match.info.id.value(), match.info.name,
				      match.info.mode, match.character });
	}
	player.sender_queue.push(std::make_shared<ListMatches>(matches_list));
}

void LobbyHandler::list_worlds()
{
	std::vector<WorldSummary> worlds_list;
	for (const auto &world : matches.list_worlds()) {
		// cppcheck-suppress useStlAlgorithm
		worlds_list.push_back(
			WorldSummary{ world.name, world.max_players });
	}
	player.sender_queue.push(std::make_shared<ListWorlds>(worlds_list));
}

LobbyHandler::MatchHandle LobbyHandler::resume(core::MatchId match_id)
{
	try {
		MatchHandle handle =
			matches.resume(match_id, username_.value(), player);
		player.sender_queue.push(
			std::make_shared<JoinMatchResult>(JoinMatchStatus::OK));
		return handle;
	} catch (const infrastructure::game::MatchNotFound &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::MATCH_NOT_FOUND));
	} catch (const infrastructure::game::NotMember &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::NOT_MEMBER));
	}
	return MatchHandle{};
}

} // namespace infrastructure::lobby
