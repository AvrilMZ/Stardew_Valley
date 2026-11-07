#ifndef MATCH_HANDLE_H
#define MATCH_HANDLE_H

#include "common/queue.h"
#include "server/application/client_request.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{

/**
 * @brief Almacena los recursoss que necesita quien se comunica con una partida,
 * sin conocer de antemano la partida a la que se unirá (queue a la que envía sus
 * pedidos y monitor en el que está registrada su queue para recibir comandos).
 */
struct MatchHandle {
	Queue<application::ClientRequest> *requests;
	infrastructure::net::ClientsMonitor *clients_monitor;
};

} // namespace infrastructure::game

#endif // MATCH_HANDLE_H
