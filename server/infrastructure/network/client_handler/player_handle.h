#ifndef PLAYER_HANDLE_H
#define PLAYER_HANDLE_H

#include <memory>

#include "common/queue.h"
#include "server/core/types.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::net
{

struct PlayerHandle {
	using ServerMsg = infrastructure::net::ServerProtocol::ServerMsg;

	core::PlayerId player_id;
	Queue<std::shared_ptr<ServerMsg> > &client_queue;
};

} // namespace infrastructure::net

#endif // PLAYER_HANDLE_H
