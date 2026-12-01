#ifndef __SMESSAGE_HANDLER_H__
#define __SMESSAGE_HANDLER_H__

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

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
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;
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
	std::chrono::steady_clock::time_point last_animal_call{};
	// Alternates which species gets the next call.
	bool next_animal_is_cow = false;

	void handle_welcome(const ServerMsg &msg);
	void handle_characters(const ServerMsg &msg);
	void handle_map_layout(const ServerMsg &msg);
	// After the first snapshot, a different day shows the new day screen.
	void check_new_day(uint32_t old_day, bool first);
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

	// Compare the previous state with the one just updated by the server.
	void play_stats_sounds(const Stats &before);
	// Splits the snapshot into its independent sound events.
	void play_snapshot_sounds(const std::vector<TilledTile> &old_tilled,
				  const std::vector<EnemyState> &old_enemies,
				  const std::vector<TrapState> &old_traps,
				  bool had_local, int old_x, int old_y);
	// A crop is planted when a tilled tile gains a crop id.
	void play_crop_sounds(const std::vector<TilledTile> &old_tilled);
	// One animal call at a time, spaced out so it stays in the background.
	void play_animal_sounds();
	// Picks the species for the next call and plays its sound group.
	std::string animal_species_to_play();
	void play_animal_call(const std::string &species);

	// Enemies sound when they start moving, get hurt or die.
	void play_enemy_sounds(const std::vector<EnemyState> &old_enemies);
	// Finds an enemy in the previous snapshot and returns its old flags.
	bool previous_enemy_flags(const std::vector<EnemyState> &old_enemies,
				  const EnemyState &enemy, bool &was_alive,
				  bool &was_hurt, bool &was_moving) const;
	// Skeletons and the other kinds have different death sounds.
	void play_enemy_death(const EnemyState &enemy);

	// A flamethrower trap makes noise when it turns on.
	void play_trap_sounds(const std::vector<TrapState> &old_traps);
	bool trap_just_activated(const TrapState &trap,
				 const std::vector<TrapState> &old_traps) const;

	// A step is a change of tile of the local player.
	void play_step_sounds(bool had_local, int old_x, int old_y);
	void play_step_for_terrain(MapState::Terrain terrain);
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
