#include "map_state.h"

#include <algorithm>
#include <iterator>

#include "map_sheet_parser.h"

using MapTile = Protocol::Server::Message::DTO::MapTile;
using TilledTile = Protocol::Server::Message::DTO::TilledTile;

MapState::MapState()
	: width(0)
	, height(0)
	, changed(false)
{
}

void MapState::update(uint32_t new_width, uint32_t new_height,
		      const std::vector<std::string> &new_paths,
		      const std::vector<MapTile> &new_tiles,
		      const std::vector<MapTile> &new_overlays,
		      const std::vector<MapTile> &new_elements)
{
	width = new_width;
	height = new_height;
	sheets.clear();
	std::transform(new_paths.begin(), new_paths.end(),
		       std::back_inserter(sheets), sheet_from_server_path);

	tiles = new_tiles;
	overlays = new_overlays;
	elements = new_elements;
	changed = true;
}

uint32_t MapState::get_width() const
{
	return width;
}

uint32_t MapState::get_height() const
{
	return height;
}

bool MapState::has_changed() const
{
	return changed;
}

void MapState::known_change()
{
	changed = false;
}

MapSheet MapState::sheet_of(const MapTile &tile) const
{
	return sheets.at(tile.path_index);
}

const std::vector<MapTile> &MapState::get_tiles() const
{
	return tiles;
}

const std::vector<MapTile> &MapState::get_overlays() const
{
	return overlays;
}

const std::vector<MapTile> &MapState::get_elements() const
{
	return elements;
}

const std::vector<TilledTile> &MapState::get_tilled_tiles() const
{
	return tilled_tiles;
}

void MapState::update_tilled_tiles(const std::vector<TilledTile> &new_tiles)
{
	tilled_tiles = new_tiles;
}
