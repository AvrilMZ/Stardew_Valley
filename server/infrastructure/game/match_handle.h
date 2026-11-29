#ifndef MATCH_HANDLE_H
#define MATCH_HANDLE_H

#include <string>

#include "common/queue.h"
#include "common/customization/character.h"
#include "server/core/types.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Almacena los recursos que necesita quien se comunica con una partida,
 * sin conocer de antemano la partida a la que se unirá (su ID de jugador,
 * customización de personaje, queue a la que envía sus pedidos y monitor en el
 * que está registrada su queue para recibir comandos).
 */
struct MatchHandle {
	std::string username;
	core::PlayerId player_id;
	Customization::Character character;
	Queue<application::ClientRequest> *requests;
	infrastructure::net::ClientsMonitor *clients_monitor;
};

} // namespace infrastructure::game

#endif // MATCH_HANDLE_H
