#include "map_state.h"

#include <algorithm>

#include "client/src/view/constants/sprite_sizes.h"

namespace Floors = SpriteSizes::Floors;

MapState::MapState()
	: FLOOR_TERRAINS({
		  { { MapSheet::TILESETS, Floors::GRASS.x, Floors::GRASS.y },
		    Terrain::GRASS },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::SAND.x,
		      Floors::SAND.y },
		    Terrain::SAND },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::STONE.x,
		      Floors::STONE.y },
		    Terrain::STONE },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::WOOD.x,
		      Floors::WOOD.y },
		    Terrain::WOOD },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::DIRT.x,
		      Floors::DIRT.y },
		    Terrain::DIRT },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::PARQUET.x,
		      Floors::PARQUET.y },
		    Terrain::WOOD },
		  { { MapSheet::WALLS_AND_FLOORS, Floors::BRICK.x,
		      Floors::BRICK.y },
		    Terrain::STONE },
	  })
	, width(0)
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

MapSheet MapState::sheet_of(const MapTile &tile) const
{
	if (tile.asset_id > static_cast<uint32_t>(MapSheet::LAST)) {
		return MapSheet::NONE;
	}
	return static_cast<MapSheet>(tile.asset_id);
}

bool MapState::is_dungeon() const
{
	auto from_dungeon = [this](const MapTile &tile) {
		return sheet_of(tile) == MapSheet::DUNGEON;
	};
	auto element_from_dungeon =
		[&from_dungeon](const MapElementTile &element) {
			return from_dungeon(element.tile);
		};

	return std::any_of(tiles.begin(), tiles.end(), from_dungeon) ||
	       std::any_of(overlays.begin(), overlays.end(), from_dungeon) ||
	       std::any_of(elements.begin(), elements.end(),
			   element_from_dungeon);
}

MapState::Terrain MapState::material_of(const MapTile &tile) const
{
	const MapSheet sheet = sheet_of(tile);
	if (sheet == MapSheet::GRASS) {
		return Terrain::GRASS;
	}
	auto found =
		FLOOR_TERRAINS.find({ sheet, static_cast<int>(tile.sprite_x),
				      static_cast<int>(tile.sprite_y) });
	if (found == FLOOR_TERRAINS.end()) {
		return Terrain::NONE;
	}
	return found->second;
}

MapState::Terrain MapState::terrain_at(const math::Coordinate &coordinate) const
{
	auto at_coordinate = [&coordinate](const MapTile &tile) {
		return tile.coordinate == coordinate;
	};

	auto overlay =
		std::find_if(overlays.begin(), overlays.end(), at_coordinate);
	if (overlay != overlays.end()) {
		return material_of(*overlay);
	}
	auto tile = std::find_if(tiles.begin(), tiles.end(), at_coordinate);
	if (tile != tiles.end()) {
		return material_of(*tile);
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
