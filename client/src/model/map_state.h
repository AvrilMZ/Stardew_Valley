#ifndef __MAP_STATE_H__
#define __MAP_STATE_H__

#include <cstdint>
#include <map>
#include <optional>
#include <tuple>
#include <vector>

#include "common/map_sheet.h"
#include "common/math/coordinate.h"
#include "common/protocol/server/message/dto/animal_state_dto.h"
#include "common/protocol/server/message/dto/dungeon_chest_state_dto.h"
#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/map_element_tile.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/mineral_tile_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"
#include "common/protocol/server/message/dto/trap_state_dto.h"

// Stores the last map layout sent by the server.
class MapState {
    public:
	enum class Terrain { NONE, GRASS, DIRT, SAND, STONE, WOOD };

    private:
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;
	using MineralTile = Protocol::Server::Message::DTO::MineralTile;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;
	using TrapState = Protocol::Server::Message::DTO::TrapState;
	using EnemyState = Protocol::Server::Message::DTO::EnemyState;
	using AnimalState = Protocol::Server::Message::DTO::AnimalState;
	using DungeonChestState =
		Protocol::Server::Message::DTO::DungeonChestState;

	// Sheet and top-left corner of a floor sprite.
	using FloorSprite = std::tuple<MapSheet, int, int>;

	const std::map<FloorSprite, Terrain> FLOOR_TERRAINS;
	uint32_t width;
	uint32_t height;
	bool changed;

	std::vector<MapTile> tiles;
	std::vector<MapTile> overlays;
	std::vector<MapElementTile> elements;
	std::vector<MineralTile> mineral_tiles;
	std::vector<TilledTile> tilled_tiles;
	std::vector<EnemyState> enemies;
	std::vector<AnimalState> animals;
	std::vector<DungeonChestState> dungeon_chests;
	std::vector<TrapState> traps;

	Terrain material_of(const MapTile &tile) const;

	MapState(const MapState &) = delete;
	MapState &operator=(const MapState &) = delete;

    public:
	MapState();

	void update(uint32_t new_width, uint32_t new_height,
		    const std::vector<MapTile> &new_tiles,
		    const std::vector<MapTile> &new_overlays,
		    const std::vector<MapElementTile> &new_elements);

	uint32_t get_width() const;

	uint32_t get_height() const;

	// True if a new layout arrived.
	bool has_changed() const;

	// True when the current layout belongs to a dungeon.
	bool is_dungeon() const;

	void known_change();

	MapSheet sheet_of(const MapTile &tile) const;

	// Floor material under a tile coordinate. Overlays take precedence.
	Terrain terrain_at(const math::Coordinate &coordinate) const;

	const std::vector<MapTile> &get_tiles() const;

	const std::vector<MapTile> &get_overlays() const;

	const std::vector<MapElementTile> &get_elements() const;

	const std::vector<MineralTile> &get_mineral_tiles() const;
	void update_mineral_tiles(const std::vector<MineralTile> &new_tiles);

	const std::vector<TilledTile> &get_tilled_tiles() const;
	std::optional<TilledTile> tilled_at(const math::Coordinate &tile) const;
	void update_tilled_tiles(const std::vector<TilledTile> &new_tiles);

	bool has_bed_at(const math::Coordinate &tile) const;

	const std::vector<EnemyState> &get_enemies() const;
	void update_enemies(const std::vector<EnemyState> &new_enemies);

	const std::vector<AnimalState> &get_animals() const;
	void update_animals(const std::vector<AnimalState> &new_animals);

	const std::vector<DungeonChestState> &get_dungeon_chests() const;
	void
	update_dungeon_chests(const std::vector<DungeonChestState> &new_chests);

	const std::vector<TrapState> &get_traps() const;
	void update_traps(const std::vector<TrapState> &new_traps);

	~MapState() = default;
};

#endif // __MAP_STATE_H__
