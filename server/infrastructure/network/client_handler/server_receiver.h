#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include "common/thread.h"
#include "server/application/client_request.h"
#include "server/infrastructure/game/match_handle.h"
#include "server/infrastructure/lobby/lobby_handler.h"
#include "server/infrastructure/network/server_protocol.h"

namespace infrastructure::net
{

class ServerReceiver : public Thread {
    private:
	using ClientMsg = ServerProtocol::ClientMsg;

	core::PlayerId client_id;
	ServerProtocol &protocol;
	infrastructure::lobby::LobbyHandler &lobby;
	infrastructure::game::MatchHandle match;

	void wait_for_match();

    public:
	ServerReceiver(core::PlayerId client_id, ServerProtocol &protocol,
		       infrastructure::lobby::LobbyHandler &lobby);

	void run() override;
};

} // namespace infrastructure::net

#endif // SERVER_RECEIVER_H
