#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "chat_state.h"
#include "inventory.h"
#include "map_state.h"
#include "players_state.h"
#include "common/protocol/server/message/dto/community_set_dto.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"

// Gift offer that the local player has to accepto or reject.
struct PendingGift {
	uint32_t offer_id;
	std::string sender;
	std::string item;
};

// Represents the current state of the world obtained from each snapshot.
class WorldState {
    private:
	using CommunitySet = Protocol::Server::Message::DTO::CommunitySet;
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;

	bool game_completed = false;
	std::string multiplayer_code; // "" si el código aún no se solicitó
	PlayersState match_players;
	MapState current_map;
	GameTime game_time{};
	Inventory local_inventory;
	PlayerStats local_stats{};
	ChatState chat_state;
	std::vector<CommunitySet> community_sets; // community center status
	std::optional<PendingGift> pending_gift; // vacío si no hay oferta

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	bool is_game_completed() const;
	void set_game_completed();

	const std::string &get_multiplayer_code() const;
	void set_multiplayer_code(const std::string &code);

	const GameTime &get_game_time() const;
	void update_game_time(const GameTime &snapshot_game_time);

	const PlayerStats &get_stats() const;
	void update_stats(const PlayerStats &new_stats);

	const std::vector<CommunitySet> &get_community_sets() const;
	void update_community_sets(const std::vector<CommunitySet> &new_sets);

	const std::optional<PendingGift> &get_pending_gift() const;
	void set_pending_gift(const PendingGift &gift);
	void clear_pending_gift();

	PlayersState &players();
	const PlayersState &players() const;

	MapState &map();
	const MapState &map() const;

	Inventory &inventory();
	const Inventory &inventory() const;

	ChatState &chat();
	const ChatState &chat() const;

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
