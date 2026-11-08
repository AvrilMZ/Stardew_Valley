#include "lobby_handler.h"

#include <memory>
#include <string>

#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"

using Protocol::Server::Message::Lobby::JoinMatchStatus;
using Protocol::Server::Message::Lobby::JoinMatchResult;

namespace infrastructure::lobby
{

LobbyHandler::LobbyHandler(
	infrastructure::game::MatchesMonitor &matches_monitor,
	const infrastructure::net::PlayerHandle &player_handle)
	: matches(matches_monitor)
	, player(player_handle)
{
}

LobbyHandler::MatchHandle LobbyHandler::create(const std::string &name)
{
	infrastructure::game::Match &match =
		matches.create_and_join(name, player);
	player.sender_queue.push(
		std::make_shared<JoinMatchResult>(JoinMatchStatus::OK));
	return infrastructure::game::MatchHandle{
		&match.get_requests_queue(), &match.get_clients_monitor()
	};
}

LobbyHandler::MatchHandle LobbyHandler::join(core::MatchId match_id)
{
	try {
		infrastructure::game::Match &match =
			matches.join(match_id, player);
		player.sender_queue.push(
			std::make_shared<JoinMatchResult>(JoinMatchStatus::OK));
		return infrastructure::game::MatchHandle{
			&match.get_requests_queue(),
			&match.get_clients_monitor()
		};
	} catch (const infrastructure::game::MatchNotFound &) {
		player.sender_queue.push(std::make_shared<JoinMatchResult>(
			JoinMatchStatus::MATCH_NOT_FOUND));
		return infrastructure::game::MatchHandle{};
	}
	// TODO: catch MatchFull
}

} // namespace infrastructure::lobby
