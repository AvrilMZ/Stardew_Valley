#ifndef __SMESSAGE_HANDLER_H__
#define __SMESSAGE_HANDLER_H__

#include <functional>
#include <map>
#include <memory>

#include "client/src/model/world_state.h"
#include "client/src/net/client_protocol.h"
#include "common/protocol/server/opcode.h"
#include "common/queue.h"

// Handles server messages and updates the world state accordingly.
class SmessageHandler {
    private:
	using ServerMsg = ClientProtocol::ServerMsg;
	using Opcode = Protocol::Server::Message::Opcode;
	using Handler = std::function<void(const ServerMsg &)>;

	Queue<std::shared_ptr<ServerMsg> > &server_messages;
	WorldState &world_state;
	std::map<Opcode, Handler> handlers;

	void handle_welcome(const ServerMsg &msg);
	void handle_characters(const ServerMsg &msg);
	void handle_map_layout(const ServerMsg &msg);
	void handle_world_snapshot(const ServerMsg &msg);
	void handle_player_inventory(const ServerMsg &msg);
	void handle_player_stats(const ServerMsg &msg);
	void handle_multiplayer_code(const ServerMsg &msg);
	void handle_chat_update(const ServerMsg &msg);
	void handle_community_status_update(const ServerMsg &msg);
	void handle_community_status_open();
	void handle_dungeon_chests(const ServerMsg &msg);
	void handle_gift_offer(const ServerMsg &msg);
	void handle_gift_cancelled();
	void handle_sleep_confirm();
	void handle_game_completed();

	SmessageHandler(const SmessageHandler &) = delete;
	SmessageHandler &operator=(const SmessageHandler &) = delete;

    public:
	SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
			WorldState &world_state);

	void handle();

	~SmessageHandler() = default;
};

#endif // __SMESSAGE_HANDLER_H__
