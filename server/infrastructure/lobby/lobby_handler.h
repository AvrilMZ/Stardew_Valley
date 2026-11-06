#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <string>

#include "server/infrastructure/game/match_handle.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/network/client_handler/player_handle.h"

namespace infrastructure::lobby
{

class LobbyHandler {
    private:
	using MatchHandle = infrastructure::game::MatchHandle;

	infrastructure::game::MatchesMonitor &matches;
	const infrastructure::net::PlayerHandle &player;

    public:
	LobbyHandler(infrastructure::game::MatchesMonitor &matches_monitor,
		     const infrastructure::net::PlayerHandle &player_handle);

	/**
	 * @brief Crea una partida con el nombre recibido y une al cliente.
	 *
	 * @return Devuelve los recursos necesarios para comunicarse con la
     * partida creada.
	 */
	MatchHandle create(const std::string &name);

	/**
	 * @brief Une al cliente a la partida con el código ingresado.
	 *
	 * @return Devuelve los recursos necesarios para comunicarse con
     * la partida creada.
	 * @throws MatchNotFound si no existe una partida con ese código.
	 */
	MatchHandle join(core::MatchId match_id);
};

} // namespace infrastructure::lobby

#endif // LOBBY_HANDLER_H
