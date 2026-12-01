#include "world_map_state.h"

#include <algorithm>
#include <map>
#include <vector>

WorldMapState::WorldMapState()
	: opened(false)
{
}

bool WorldMapState::is_open() const
{
	return opened;
}

void WorldMapState::open()
{
	opened = true;
}

void WorldMapState::close()
{
	opened = false;
	locations.clear();
}

void WorldMapState::set_overview(const std::vector<MapInfo> &new_maps,
				 const std::vector<PointOfInterest> &new_points)
{
	maps = new_maps;
	points = new_points;
}

// MapState can't be copied: it's built in place the first time.
void WorldMapState::set_preview(uint16_t map_id, uint32_t width,
				uint32_t height,
				const std::vector<MapTile> &tiles,
				const std::vector<MapTile> &overlays,
				const std::vector<MapElementTile> &elements)
{
	MapState &preview = previews.try_emplace(map_id).first->second;
	preview.update(width, height, tiles, overlays, elements);
}

void WorldMapState::set_locations(
	const std::vector<PlayerLocation> &new_locations)
{
	locations = new_locations;
}

const std::vector<WorldMapState::MapInfo> &WorldMapState::get_maps() const
{
	return maps;
}

const std::vector<WorldMapState::PointOfInterest> &
WorldMapState::get_points() const
{
	return points;
}

const std::vector<WorldMapState::PlayerLocation> &
WorldMapState::get_locations() const
{
	return locations;
}

bool WorldMapState::has_preview(uint16_t map_id) const
{
	return previews.count(map_id) > 0;
}

const MapState &WorldMapState::preview_of(uint16_t map_id) const
{
	return previews.at(map_id);
}

const std::map<uint16_t, MapState> &WorldMapState::get_previews() const
{
	return previews;
}

bool WorldMapState::previews_changed() const
{
	return std::any_of(previews.begin(), previews.end(),
			   [](const auto &entry) {
				   return entry.second.has_changed();
			   });
}

void WorldMapState::known_previews_change()
{
	for (auto &[map_id, preview] : previews) {
		preview.known_change();
	}
}
