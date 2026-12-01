#ifndef __WORLD_SOUNDS_H__
#define __WORLD_SOUNDS_H__

#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "snapshot_before.h"
#include "client/src/model/world_state.h"

class SoundManager;

// Plays the sounds of the changes confirmed by the server.
class WorldSounds {
    private:
	using Stats = Protocol::Server::Message::DTO::Stats;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;
	using TrapState = Protocol::Server::Message::DTO::TrapState;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;
	// Name of the event and the sounds it uses.
	using SoundEvent = std::pair<std::string, std::vector<std::string> >;

	SoundManager &sounds;
	const WorldState &world_state;
	const std::map<MapState::Terrain, SoundEvent> STEP_SOUNDS;
	const std::map<std::string, SoundEvent> ANIMAL_SOUNDS;
	std::chrono::steady_clock::time_point last_step;
	std::chrono::steady_clock::time_point last_animal_call;
	// Alternates which species gets the next call.
	bool next_animal_is_cow;

	void play(const SoundEvent &event);

	void play_crop_sounds(const std::vector<TilledTile> &old_tilled);
	std::string animal_species_to_play();
	void play_animal_sounds();
	std::optional<EnemyState>
	previous_enemy(const std::vector<EnemyState> &old_enemies,
		       const EnemyState &enemy) const;
	void play_enemy_death(const EnemyState &enemy);
	void play_enemy_sounds(const std::vector<EnemyState> &old_enemies);

	bool trap_just_activated(const TrapState &trap,
				 const std::vector<TrapState> &old_traps) const;
	void play_trap_sounds(const std::vector<TrapState> &old_traps);
	void play_step_sounds(bool had_local, int old_x, int old_y);

	WorldSounds(const WorldSounds &) = delete;
	WorldSounds &operator=(const WorldSounds &) = delete;

    public:
	WorldSounds(SoundManager &sounds, const WorldState &world_state);

	void on_chat(const std::string &sender, const std::string &text);
	void on_map_loaded();
	void on_first_snapshot();
	void on_snapshot(const SnapshotBefore &before);
	void on_stats_changed(const Stats &before);
	void
	on_chests_changed(const std::vector<DungeonChestState> &old_chests);
	void on_community_changed(const std::vector<CommunitySet> &old_sets);
	void on_chest_opened();
	void on_game_completed();

	~WorldSounds() = default;
};

#endif // __WORLD_SOUNDS_H__
