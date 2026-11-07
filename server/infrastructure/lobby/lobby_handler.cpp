#include "lobby_handler.h"

#include <string>

namespace infrastructure::lobby
{

// TODO: Agregar mensajes de respuesta al cliente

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
	return infrastructure::game::MatchHandle{
		&match.get_requests_queue(), &match.get_clients_monitor()
	};
}

LobbyHandler::MatchHandle LobbyHandler::join(core::MatchId match_id)
{
	infrastructure::game::Match &match = matches.join(match_id, player);
	return infrastructure::game::MatchHandle{
		&match.get_requests_queue(), &match.get_clients_monitor()
	};
}

} // namespace infrastructure::lobby
