#ifndef __MAP_STATE_H__
#define __MAP_STATE_H__

#include <cstdint>
#include <vector>
#include <string>

#include "common/map_sheet.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/tilled_tile_dto.h"

// Stores the last map layout sent by the server.
class MapState {
    private:
	using MapTile = Protocol::Server::Message::DTO::MapTile;
	using TilledTile = Protocol::Server::Message::DTO::TilledTile;

	uint32_t width;
	uint32_t height;
	bool changed;

	std::vector<MapSheet> sheets;
	std::vector<MapTile> tiles;
	std::vector<MapTile> overlays;
	std::vector<MapTile> elements;
	std::vector<TilledTile> tilled_tiles;

	MapState(const MapState &) = delete;
	MapState &operator=(const MapState &) = delete;

    public:
	MapState();

	void update(uint32_t new_width, uint32_t new_height,
		    const std::vector<std::string> &new_paths,
		    const std::vector<MapTile> &new_tiles,
		    const std::vector<MapTile> &new_overlays,
		    const std::vector<MapTile> &new_elements);

	uint32_t get_width() const;

	uint32_t get_height() const;

	// True if a new layout arrived.
	bool has_changed() const;

	void known_change();

	MapSheet sheet_of(const MapTile &tile) const;

	const std::vector<MapTile> &get_tiles() const;

	const std::vector<MapTile> &get_overlays() const;

	const std::vector<MapTile> &get_elements() const;

	const std::vector<TilledTile> &get_tilled_tiles() const;
	void update_tilled_tiles(const std::vector<TilledTile> &new_tiles);

	~MapState() = default;
};

#endif // __MAP_STATE_H__
