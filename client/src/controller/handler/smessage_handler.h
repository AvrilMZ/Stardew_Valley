#ifndef __SMESSAGE_HANDLER_H__
#define __SMESSAGE_HANDLER_H__

#include <functional>
#include <map>
#include <memory>
#include <vector>

#include "client/src/model/world_state.h"
#include "client/src/net/client_protocol.h"
#include "client/src/sound/snapshot_before.h"
#include "client/src/sound/world_sounds.h"
#include "common/protocol/server/opcode.h"
#include "common/queue.h"

class SoundManager;

// Handles server messages and updates the world state accordingly. Tells
// WorldSounds what changed, so it can play the sounds.
class SmessageHandler {
    private:
	using ServerMsg = ClientProtocol::ServerMsg;
	using Opcode = Protocol::Server::Message::Opcode;
	using Handler = std::function<void(const ServerMsg &)>;
	using Stats = Protocol::Server::Message::DTO::Stats;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;

	Queue<std::shared_ptr<ServerMsg> > &server_messages;
	WorldState &world_state;
	WorldSounds world_sounds;
	std::map<Opcode, Handler> handlers;

	// The first value of each message is state, not a change: don't play it.
	bool got_stats;
	bool got_snapshot;
	bool got_chests;
	bool got_community;

	void handle_welcome(const ServerMsg &msg);
	void handle_characters(const ServerMsg &msg);
	void handle_map_layout(const ServerMsg &msg);
	// After the first snapshot, a different day shows the new day screen.
	void check_new_day(uint32_t old_day, bool first);
	// What the world looks like before applying a snapshot.
	SnapshotBefore capture_snapshot() const;
	void handle_world_snapshot(const ServerMsg &msg);
	void handle_world_overview(const ServerMsg &msg);
	void handle_map_preview(const ServerMsg &msg);
	void handle_player_locations(const ServerMsg &msg);
	void handle_player_action(const ServerMsg &msg);
	void handle_player_inventory(const ServerMsg &msg);
	void handle_player_stats(const ServerMsg &msg);
	void handle_multiplayer_code(const ServerMsg &msg);
	void handle_chat_update(const ServerMsg &msg);
	void handle_community_status_update(const ServerMsg &msg);
	void handle_community_status_open();
	void handle_dungeon_chests(const ServerMsg &msg);
	void handle_container_open(const ServerMsg &msg);
	void handle_container_close();
	void handle_gift_offer(const ServerMsg &msg);
	void handle_gift_cancelled();
	void handle_sleep_confirm();
	void handle_game_completed();

	SmessageHandler(const SmessageHandler &) = delete;
	SmessageHandler &operator=(const SmessageHandler &) = delete;

    public:
	SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
			WorldState &world_state, SoundManager &sounds);

	void handle();

	~SmessageHandler() = default;
};

#endif // __SMESSAGE_HANDLER_H__
