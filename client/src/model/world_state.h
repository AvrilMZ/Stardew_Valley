#ifndef __WORLD_STATE_H__
#define __WORLD_STATE_H__

#include <string>
#include <vector>

#include "inventory.h"
#include "player_manager.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"

// Represents the current state of the game world obtained from each snapshot.
class WorldState {
    private:
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using PlayerStats = Protocol::Server::Message::DTO::Stats;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;

	std::string multiplayer_code; // "" si el código aún no se solicitó
	PlayerManager player_manager;
	GameTime game_time{};
	Inventory local_inventory;
	PlayerStats local_stats{};

	// Map data
	uint32_t map_width{};
	uint32_t map_height{};
	std::vector<std::string> asset_paths;
	std::vector<MapTile> tiles;
	std::vector<MapTile> overlays;
	std::vector<MapTile> elements;
	std::vector<TilledTile> tilled_tiles;

	// TileMap map;  -> render map

	WorldState(const WorldState &) = delete;
	WorldState &operator=(const WorldState &) = delete;

    public:
	WorldState() = default;

	const std::string &get_multiplayer_code() const;
	void set_multiplayer_code(const std::string &code);

	const GameTime &get_game_time() const;
	void update_game_time(const GameTime &snapshot_game_time);

	const PlayerStats &get_stats() const;
	void update_stats(const PlayerStats &new_stats);

	PlayerManager &players();
	const PlayerManager &players() const;

	Inventory &inventory();
	const Inventory &inventory() const;

	void update_map(uint32_t width, uint32_t height,
			const std::vector<std::string> &new_paths,
			const std::vector<MapTile> &new_tiles,
			const std::vector<MapTile> &new_overlays,
			const std::vector<MapTile> &new_elements);

	uint32_t get_map_width() const;

	uint32_t get_map_height() const;

	const std::vector<std::string> &get_asset_paths() const;

	const std::vector<MapTile> &get_map_tiles() const;

	const std::vector<MapTile> &get_map_overlays() const;

	const std::vector<MapTile> &get_map_elements() const;

	const std::vector<TilledTile> &get_tilled_tiles() const;
	void update_tilled_tiles(const std::vector<TilledTile> &new_tiles);

	~WorldState() = default;
};

#endif // __WORLD_STATE_H__
