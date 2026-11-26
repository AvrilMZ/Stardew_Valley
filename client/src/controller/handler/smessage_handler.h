#ifndef __SMESSAGE_HANDLER_H__
#define __SMESSAGE_HANDLER_H__

#include <chrono>
#include <functional>
#include <map>
#include <memory>

#include "client/src/model/entities/player.h"
#include "client/src/model/world_state.h"
#include "client/src/net/client_protocol.h"
#include "common/protocol/server/opcode.h"
#include "common/queue.h"

class SoundManager;

// Handles server messages, updates the world state accordingly and plays the
// sounds of the confirmed changes.
class SmessageHandler {
    private:
	using ServerMsg = ClientProtocol::ServerMsg;
	using Opcode = Protocol::Server::Message::Opcode;
	using Handler = std::function<void(const ServerMsg &)>;
	using Stats = Protocol::Server::Message::DTO::Stats;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;
	using TrapState = Protocol::Server::Message::DTO::TrapState;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;

	Queue<std::shared_ptr<ServerMsg> > &server_messages;
	WorldState &world_state;
	SoundManager &sounds;
	std::map<Opcode, Handler> handlers;

	// The first value of each message is state, not a change: don't play it.
	bool got_stats = false;
	bool got_snapshot = false;
	bool got_chests = false;
	bool got_community = false;
	std::chrono::steady_clock::time_point last_step{};

	void handle_welcome(const ServerMsg &msg);
	void handle_characters(const ServerMsg &msg);
	void handle_map_layout(const ServerMsg &msg);
	void handle_world_snapshot(const ServerMsg &msg);
	void handle_player_inventory(const ServerMsg &msg);
	void handle_player_stats(const ServerMsg &msg);
	void handle_multiplayer_code(const ServerMsg &msg);
	void handle_chat_update(const ServerMsg &msg);
	void handle_community_status(const ServerMsg &msg);
	void handle_dungeon_chests(const ServerMsg &msg);
	void handle_gift_offer(const ServerMsg &msg);
	void handle_gift_cancelled();
	void handle_game_completed();

	// Compare the previous state with the one just updated by the server.
	void play_stats_sounds(const Stats &before);
	// Splits the snapshot into its two independent sound events.
	void play_snapshot_sounds(const std::vector<TilledTile> &old_tilled,
				  const std::vector<TrapState> &old_traps,
				  bool had_local, int old_x, int old_y);
	// A crop is planted when a tilled tile gains a crop id.
	void play_crop_sounds(const std::vector<TilledTile> &old_tilled);
	// A flamethrower trap makes noise when it turns on.
	void play_trap_sounds(const std::vector<TrapState> &old_traps);
	// A step is a change of tile of the local player.
	void play_step_sounds(bool had_local, int old_x, int old_y);
	void
	play_chest_sounds(const std::vector<DungeonChestState> &old_chests);
	void play_community_sounds(const std::vector<CommunitySet> &old_sets);

	SmessageHandler(const SmessageHandler &) = delete;
	SmessageHandler &operator=(const SmessageHandler &) = delete;

    public:
	SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
			WorldState &world_state, SoundManager &sounds);

	void handle();

	~SmessageHandler() = default;
};

#endif // __SMESSAGE_HANDLER_H__
