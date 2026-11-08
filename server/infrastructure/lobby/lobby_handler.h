#ifndef LOBBY_HANDLER_H
#define LOBBY_HANDLER_H

#include <string>

#include "common/protocol/server/message/dto/match_summary_dto.h"
#include "server/infrastructure/game/match_handle.h"
#include "server/infrastructure/game/matches_monitor.h"
#include "server/infrastructure/network/client_handler/player_handle.h"

namespace infrastructure::lobby
{

class LobbyHandler {
    private:
	using MatchHandle = infrastructure::game::MatchHandle;
	using MatchSummary = Protocol::Server::Message::DTO::MatchSummary;

	infrastructure::game::MatchesMonitor &matches;
	const infrastructure::net::PlayerHandle player;

    public:
	LobbyHandler(infrastructure::game::MatchesMonitor &matches_monitor,
		     const infrastructure::net::PlayerHandle &player_handle);

	/**
	 * @brief Crea una partida con el nombre recibido y une al cliente.
	 * Pushea a la queue del cliente un mensaje JoinMatchResult indicando
	 * la creación exitosa de la partida.
	 *
	 * @return Devuelve los recursos necesarios para comunicarse con la
     * partida creada.
	 */
	MatchHandle create(const std::string &name);

	/**
	 * @brief Une al cliente a la partida con el código ingresado.
	 * Pushea a la queue del cliente un mensaje JoinMatchResult indicando
	 * el resultado de la acción:
	 * - JoinMatchStatus::OK : fue posible.
	 * - JoinMatchStatus::MATCH_NOT_FOUND si el código era inválido.
	 * - JoinMatchStatus::MATCH_FULL si la partida ya estaba completa.
	 * 
	 * @return Devuelve los recursos necesarios para comunicarse con
     * la partida a la que se unió. Si la acción no pudo efectuarse (ya
	 * sea porque el código ingresado era inválido o porque la partida
	 * ya cumplía con el máximo de jugadores), los recursos se devuelven
	 * en nullptr.
	 */
	MatchHandle join(core::MatchId match_id);

	/**
	 * @return Devuelve el listado de partidas existentes.
	 * No se devuelve una partida en sí, sino un resumen de ellas:
	 * - ID / Código de invitación
	 * - Nombre
	 * - Modo: Single player / Multiplayer
	 * - Nombre del personaje de quien realiza el pedido
	 * - Customización del personaje de quien realiza el pedido
	 */

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO IMPORTANTE: FILTRAR DESPUÉS POR PARTIDAS DEL JUGADOR
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	void list_matches();
};

} // namespace infrastructure::lobby

#endif // LOBBY_HANDLER_H
