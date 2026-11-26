#include "map_state.h"

#include "client/src/view/view_constants.h"

MapState::MapState()
	: width(0)
	, height(0)
	, changed(false)
{
}

void MapState::update(uint32_t new_width, uint32_t new_height,
		      const std::vector<MapTile> &new_tiles,
		      const std::vector<MapTile> &new_overlays,
		      const std::vector<MapElementTile> &new_elements)
{
	width = new_width;
	height = new_height;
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

bool MapState::is_dungeon() const
{
	for (const MapTile &tile : tiles) {
		if (sheet_of(tile) == MapSheet::DUNGEON) {
			return true;
		}
	}

	for (const MapTile &tile : overlays) {
		if (sheet_of(tile) == MapSheet::DUNGEON) {
			return true;
		}
	}

	for (const MapElementTile &element : elements) {
		if (sheet_of(element.tile) == MapSheet::DUNGEON) {
			return true;
		}
	}

	return false;
}

MapSheet MapState::sheet_of(const MapTile &tile) const
{
	if (tile.asset_id > static_cast<uint32_t>(MapSheet::LAST)) {
		return MapSheet::NONE;
	}
	return static_cast<MapSheet>(tile.asset_id);
}

MapState::Terrain MapState::material_of(const MapTile &tile) const
{
	const MapSheet sheet = sheet_of(tile);
	if (sheet == MapSheet::GRASS) {
		return Terrain::GRASS;
	}
	if (sheet == MapSheet::TILESETS &&
	    tile.sprite_x == SpriteSizes::Floors::GRASS.x &&
	    tile.sprite_y == SpriteSizes::Floors::GRASS.y) {
		return Terrain::GRASS;
	}
	if (sheet != MapSheet::WALLS_AND_FLOORS) {
		return Terrain::NONE;
	}
	if (tile.sprite_x == SpriteSizes::Floors::SAND.x &&
	    tile.sprite_y == SpriteSizes::Floors::SAND.y) {
		return Terrain::SAND;
	}
	if (tile.sprite_x == SpriteSizes::Floors::STONE.x &&
	    tile.sprite_y == SpriteSizes::Floors::STONE.y) {
		return Terrain::STONE;
	}
	if (tile.sprite_x == SpriteSizes::Floors::WOOD.x &&
	    tile.sprite_y == SpriteSizes::Floors::WOOD.y) {
		return Terrain::WOOD;
	}
	if (tile.sprite_x == SpriteSizes::Floors::DIRT.x &&
	    tile.sprite_y == SpriteSizes::Floors::DIRT.y) {
		return Terrain::DIRT;
	}
	return Terrain::NONE;
}

MapState::Terrain MapState::terrain_at(const math::Coordinate &coordinate) const
{
	for (const MapTile &tile : overlays) {
		if (tile.coordinate == coordinate) {
			return material_of(tile);
		}
	}
	for (const MapTile &tile : tiles) {
		if (tile.coordinate == coordinate) {
			return material_of(tile);
		}
	}
	return Terrain::NONE;
}

const std::vector<MapState::MapTile> &MapState::get_tiles() const
{
	return tiles;
}

const std::vector<MapState::MapTile> &MapState::get_overlays() const
{
	return overlays;
}

const std::vector<MapState::MapElementTile> &MapState::get_elements() const
{
	return elements;
}

const std::vector<MapState::MineralTile> &MapState::get_mineral_tiles() const
{
	return mineral_tiles;
}

void MapState::update_mineral_tiles(const std::vector<MineralTile> &new_tiles)
{
	mineral_tiles = new_tiles;
}

const std::vector<MapState::TilledTile> &MapState::get_tilled_tiles() const
{
	return tilled_tiles;
}

std::optional<MapState::TilledTile>
MapState::tilled_at(const math::Coordinate &tile) const
{
	for (const TilledTile &tilled : tilled_tiles) {
		// cppcheck-suppress useStlAlgorithm
		if (tilled.coordinate == tile)
			return tilled;
	}
	return std::nullopt;
}

void MapState::update_tilled_tiles(const std::vector<TilledTile> &new_tiles)
{
	tilled_tiles = new_tiles;
}

bool MapState::has_bed_at(const math::Coordinate &tile) const
{
	// cppcheck-suppress useStlAlgorithm
	for (const MapElementTile &elem : elements) {
		if (elem.tile.coordinate == tile && elem.tile.item_id == "bed")
			return true;
	}
	return false;
}

const std::vector<MapState::EnemyState> &MapState::get_enemies() const
{
	return enemies;
}

void MapState::update_enemies(const std::vector<EnemyState> &new_enemies)
{
	enemies = new_enemies;
}

const std::vector<MapState::AnimalState> &MapState::get_animals() const
{
	return animals;
}

void MapState::update_animals(const std::vector<AnimalState> &new_animals)
{
	animals = new_animals;
}

const std::vector<MapState::DungeonChestState> &
MapState::get_dungeon_chests() const
{
	return dungeon_chests;
}

void MapState::update_dungeon_chests(
	const std::vector<DungeonChestState> &new_chests)
{
	dungeon_chests = new_chests;
}

const std::vector<MapState::TrapState> &MapState::get_traps() const
{
	return traps;
}

void MapState::update_traps(const std::vector<TrapState> &new_traps)
{
	traps = new_traps;
}
