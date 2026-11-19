#ifndef CLIENTS_MONITOR_H
#define CLIENTS_MONITOR_H

#include <memory>
#include <mutex>
#include <unordered_map>

#include "server_protocol.h"
#include "common/queue.h"
#include "server/core/types.h"

namespace infrastructure::net
{

class ClientsMonitor {
    public:
	using ServerMsg = ServerProtocol::ServerMsg;

	/*
	 * Registra la cola de mensajes de un cliente.
	 * Asocia el ID del cliente con su cola de mensajes correspondiente.
	 */
	void add_client_queue(core::PlayerId client_id,
			      Queue<std::shared_ptr<ServerMsg> > &new_queue);

	/*
	 * Elimina el registro de la cola de mensajes de un cliente.
	 */
	void remove_client_queue(core::PlayerId client_id);

	/*
	 * Envía un mensaje específico a un cliente determinado.
	 * El mensaje se encola en la cola asociada al ID del cliente.
	 */
	void send_to(core::PlayerId client_id,
		     const std::shared_ptr<ServerMsg> &msg);

	/*
	 * Envía un mensaje a todos los clientes conectados actualmente.
	 * El mensaje se encola en la cola de cada cliente registrado.
	 */
	void broadcast(const std::shared_ptr<ServerMsg> &msg);

	/*
	* Envía un mensaje a todos los clientes conectados menos al indicado
	* (ej.: el que escribió en el chat, que ya ve su propio mensaje).
	*/
	void broadcast_except(core::PlayerId excluded_id,
			      const std::shared_ptr<ServerMsg> &msg);

    private:
	std::mutex mtx;
	std::unordered_map<core::PlayerId, Queue<std::shared_ptr<ServerMsg> > *>
		client_queues; // client_id, client queues
};

} // namespace infrastructure::net

#endif // CLIENTS_MONITOR_H
