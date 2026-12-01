#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include <cstdint>
#include <optional>
#include <vector>

#include "chat_state.h"
#include "chest_state.h"
#include "community_state.h"
#include "dialog_state.h"
#include "inventory.h"
#include "map_state.h"
#include "menu_state.h"
#include "settings_state.h"
#include "sleep_state.h"
#include "world_map_state.h"
#include "players_state.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Represents the current state of the world obtained from each snapshot.
class WorldState {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	PlayersState match_players;
	MapState current_map;
	GameTime game_time{};
	Inventory local_inventory;
	PlayerStats local_stats{};
	ChatState chat_state;
	CommunityState community_state;
	DialogState dialog_state;
	MenuState menu_state;
	SettingsState settings_state;
	ChestState chest_state;
	WorldMapState world_map_state;
	SleepState sleep_state;

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	const GameTime &get_game_time() const;
	void update_game_time(const GameTime &snapshot_game_time);

	const PlayerStats &get_stats() const;
	void update_stats(const PlayerStats &new_stats);

	PlayersState &players();
	const PlayersState &players() const;

	MapState &map();
	const MapState &map() const;

	Inventory &inventory();
	const Inventory &inventory() const;

	ChatState &chat();
	const ChatState &chat() const;

	CommunityState &community();
	const CommunityState &community() const;

	DialogState &dialogs();
	const DialogState &dialogs() const;

	MenuState &menu();
	const MenuState &menu() const;

	SettingsState &settings();
	const SettingsState &settings() const;

	ChestState &chest();
	const ChestState &chest() const;

	WorldMapState &world_map();
	const WorldMapState &world_map() const;

	SleepState &sleep();
	const SleepState &sleep() const;

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
