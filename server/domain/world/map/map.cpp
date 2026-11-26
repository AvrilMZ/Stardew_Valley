//
// Created by avril on 13/10/26.
//

#include "map.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "common/config.h"

namespace domain::world
{
Map::Map(const core::MapId &id, const std::string &name, const int width,
	 const int height, const MapType type, const int cavern_level)
	: id_(id)
	, name_(name)
	, width_(width)
	, height_(height)
	, type_(type)
	, cavern_level_(cavern_level)
{
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa deben ser mayores que cero");
	}

	const std::size_t tile_count = static_cast<std::size_t>(width) *
				       static_cast<std::size_t>(height);
	tiles_.resize(tile_count);
	overlays_.resize(tile_count);
	blocked_cells_.resize(tile_count);
}

core::MapId Map::get_id() const noexcept
{
	return id_;
}

std::string_view Map::get_name() const noexcept
{
	return name_;
}

int Map::get_width() const noexcept
{
	return width_;
}

int Map::get_height() const noexcept
{
	return height_;
}

MapType Map::get_type() const noexcept
{
	return type_;
}

bool Map::is_farm() const noexcept
{
	return type_ == MapType::Farm;
}

int Map::get_cavern_level() const noexcept
{
	return cavern_level_;
}

bool Map::in_bounds(const math::Coordinate c) const noexcept
{
	return c.x >= 0 && c.x < width_ && c.y >= 0 && c.y < height_;
}

const Tile *Map::tile_at(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}
	return &tiles_[index(c)];
}

bool Map::is_walkable(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	if (t == nullptr || !t->properties.walkable || t->mineral.has_value()) {
		return false;
	}

	// El portal puede compartir coordenada con una celda ocupada pero
	// debe seguir siendo transitable para permitir la entrada.
	return portal_at(c).has_value() || blocked_cells_[index(c)] == 0;
}

bool Map::is_area_walkable(const math::Coordinate units) const noexcept
{
	if (units.x < 0 || units.y < 0) {
		return false;
	}

	const int first_x = units.x / UNITS_PER_TILE;
	const int first_y = units.y / UNITS_PER_TILE;
	const int last_x = (units.x + UNITS_PER_TILE - 1) / UNITS_PER_TILE;
	const int last_y = (units.y + UNITS_PER_TILE - 1) / UNITS_PER_TILE;

	for (int y = first_y; y <= last_y; ++y) {
		for (int x = first_x; x <= last_x; ++x) {
			if (!is_walkable(math::Coordinate{ x, y })) {
				return false;
			}
		}
	}
	return true;
}

bool Map::can_till(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return is_farm() && t != nullptr && t->properties.walkable &&
	       t->properties.tillable && !t->tilled && !t->crop.has_value() &&
	       !is_blocked(c);
}

bool Map::till(const math::Coordinate c) noexcept
{
	if (!can_till(c)) {
		return false;
	}

	Tile &tile = tiles_[index(c)];
	tile.tilled = true;
	tile.properties.tillable = false;
	return true;
}

bool Map::is_tilled(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return t != nullptr && t->tilled;
}

bool Map::can_plant(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return t != nullptr && t->tilled && t->properties.plantable &&
	       !t->crop.has_value();
}

bool Map::plant(const math::Coordinate c, farming::Crop crop)
{
	if (!can_plant(c)) {
		return false;
	}

	tiles_[index(c)].crop = std::move(crop);
	return true;
}

farming::Crop *Map::crop_at(const math::Coordinate c) noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}

	std::optional<farming::Crop> &crop = tiles_[index(c)].crop;
	if (crop.has_value()) {
		return &*crop;
	}
	return nullptr;
}

const farming::Crop *Map::crop_at(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}

	const std::optional<farming::Crop> &crop = tiles_[index(c)].crop;
	if (crop.has_value()) {
		return &*crop;
	}
	return nullptr;
}

bool Map::water(const math::Coordinate c) noexcept
{
	farming::Crop *crop = crop_at(c);
	if (crop == nullptr) {
		return false;
	}
	return crop->water();
}

std::optional<farming::HarvestResult> Map::harvest(const math::Coordinate c,
						   const double luck) noexcept
{
	farming::Crop *crop = crop_at(c);
	if (crop == nullptr) {
		return std::nullopt;
	}

	std::optional<farming::HarvestResult> result = crop->harvest(luck);
	if (!result) {
		return std::nullopt;
	}

	if (!result->regenerates) {
		tiles_[index(c)].crop.reset();
	}
	return result;
}

void Map::advance_crops() noexcept
{
	for (Tile &tile : tiles_) {
		if (tile.crop.has_value()) {
			tile.crop->advance_day();
		}
	}
}

std::vector<math::Coordinate> Map::crop_positions() const
{
	std::vector<math::Coordinate> positions;
	for (int y = 0; y < height_; ++y) {
		for (int x = 0; x < width_; ++x) {
			const math::Coordinate coordinate{ x, y };
			if (tiles_[index(coordinate)].crop.has_value()) {
				positions.push_back(coordinate);
			}
		}
	}
	return positions;
}

std::vector<math::Coordinate> Map::tilled_positions() const
{
	std::vector<math::Coordinate> positions;
	for (int y = 0; y < height_; ++y) {
		for (int x = 0; x < width_; ++x) {
			const math::Coordinate coordinate{ x, y };
			if (tiles_[index(coordinate)].tilled) {
				positions.push_back(coordinate);
			}
		}
	}
	return positions;
}

const mining::MineralNode *
Map::mineral_at(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}

	const std::optional<mining::MineralNode> &mineral =
		tiles_[index(c)].mineral;
	if (mineral.has_value()) {
		return &*mineral;
	}
	return nullptr;
}

bool Map::can_place_mineral(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return t != nullptr && t->properties.walkable && !t->tilled &&
	       !t->crop.has_value() && !t->mineral.has_value() &&
	       !is_blocked(c) && !portal_at(c).has_value();
}

bool Map::place_mineral(const math::Coordinate c,
			mining::MineralNode node) noexcept
{
	if (!can_place_mineral(c)) {
		return false;
	}

	tiles_[index(c)].mineral = node;
	return true;
}

bool Map::hit_mineral(const math::Coordinate c,
		      const std::int32_t damage) noexcept
{
	if (!in_bounds(c) || damage <= 0) {
		return false;
	}

	std::optional<mining::MineralNode> &mineral = tiles_[index(c)].mineral;
	if (!mineral.has_value()) {
		return false;
	}

	mineral->hits_remaining -= damage;
	if (mineral->hits_remaining <= 0) {
		mineral.reset();
	}
	return true;
}

std::vector<math::Coordinate> Map::mineral_positions() const
{
	std::vector<math::Coordinate> positions;
	for (int y = 0; y < height_; ++y) {
		for (int x = 0; x < width_; ++x) {
			const math::Coordinate coordinate{ x, y };
			if (tiles_[index(coordinate)].mineral.has_value()) {
				positions.push_back(coordinate);
			}
		}
	}
	return positions;
}

void Map::clear_minerals() noexcept
{
	for (Tile &tile : tiles_) {
		tile.mineral.reset();
	}
}

bool Map::add_spawn_zone(const SpawnZone &zone) noexcept
{
	if (zone.width <= 0 || zone.height <= 0 || zone.origin.x < 0 ||
	    zone.origin.y < 0 || zone.origin.x + zone.width > width_ ||
	    zone.origin.y + zone.height > height_) {
		return false;
	}

	spawn_zones_.push_back(zone);
	return true;
}

const std::vector<SpawnZone> &Map::get_spawn_zones() const noexcept
{
	return spawn_zones_;
}

void Map::set_tile(const math::Coordinate c, const Tile t)
{
	if (!in_bounds(c)) {
		return;
	}

	tiles_[index(c)] = t;
}

void Map::set_overlay(const math::Coordinate c, const Tile t)
{
	if (!in_bounds(c)) {
		return;
	}

	overlays_[index(c)] = t;
}

bool Map::has_overlay(const math::Coordinate c) const noexcept
{
	return in_bounds(c) && overlays_[index(c)].has_value();
}

const Tile *Map::get_overlay_at(const math::Coordinate c) const noexcept
{
	if (!has_overlay(c)) {
		return nullptr;
	}
	return &*overlays_[index(c)];
}

void Map::add_element(MapElement element)
{
	elements_.push_back(std::move(element));
}

const std::vector<MapElement> &Map::get_elements() const noexcept
{
	return elements_;
}

void Map::add_cell(const MapCell &cell)
{
	if (!in_bounds(cell.position)) {
		return;
	}

	Tile &tile = tiles_[index(cell.position)];
	const TileProperties &properties = cell.properties;
	tile.properties.tillable =
		tile.properties.tillable && properties.tillable;
	tile.properties.plantable =
		tile.properties.plantable && properties.plantable;
	tile.properties.interactable =
		tile.properties.interactable || properties.interactable;
	tile.properties.spawn_zone =
		tile.properties.spawn_zone || properties.spawn_zone;
	tile.properties.mineral_zone =
		tile.properties.mineral_zone || properties.mineral_zone;

	if (!properties.walkable) {
		++blocked_cells_[index(cell.position)];
	}
}

void Map::remove_cell(const MapCell &cell) noexcept
{
	if (!in_bounds(cell.position) || cell.properties.walkable) {
		return;
	}

	const std::size_t i = index(cell.position);
	if (blocked_cells_[i] > 0) {
		--blocked_cells_[i];
	}
}

bool Map::is_blocked(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return false;
	}
	return blocked_cells_[index(c)] > 0;
}

int Map::get_cabin_count() const noexcept
{
	return static_cast<int>(
		std::ranges::count_if(elements_, [](const MapElement &element) {
			return element.type == MapElementType::Cabin;
		}));
}

bool Map::has_element_type(const MapElementType type) const noexcept
{
	return std::ranges::any_of(elements_,
				   [type](const MapElement &element) {
					   return element.type == type;
				   });
}

std::optional<MapPosition>
Map::portal_at(const math::Coordinate c) const noexcept
{
	for (const MapElement &element : elements_) {
		if (element.type == MapElementType::Portal &&
		    element.position == c && element.target.has_value()) {
			return element.target;
		}
	}
	return std::nullopt;
}

bool Map::add_placeable(std::unique_ptr<decoration::Placeable> placeable)
{
	const bool added = placeables_.add(std::move(placeable));
	if (added) {
		++layout_revision_;
	}
	return added;
}

bool Map::can_place_placeable(const math::Coordinate c) const noexcept
{
	const Tile *tile = tile_at(c);
	return tile != nullptr && tile->properties.walkable && !tile->tilled &&
	       !tile->crop.has_value() && !tile->mineral.has_value() &&
	       !is_blocked(c) && !portal_at(c).has_value() &&
	       !has_element_at(c) && placeable_at(c) == nullptr;
}

const decoration::Placeable *
Map::placeable_at(const math::Coordinate c) const noexcept
{
	for (const decoration::Placeable *placeable :
	     placeables_.get_all()) {
		if (placeable->get_position().coordinate == c) {
			return placeable;
		}
	}
	return nullptr;
}

bool Map::has_element_at(const math::Coordinate c) const noexcept
{
	return std::ranges::any_of(
		elements_, [c](const MapElement &element) {
			return element.position == c;
		});
}

std::uint64_t Map::get_layout_revision() const noexcept
{
	return layout_revision_;
}

decoration::Placeable *Map::find_placeable(const core::PlaceableId id) noexcept
{
	return placeables_.find(id);
}

const decoration::Placeable *
Map::find_placeable(const core::PlaceableId id) const noexcept
{
	return placeables_.find(id);
}

std::size_t Map::placeable_count() const noexcept
{
	return placeables_.placeable_count();
}

std::size_t Map::bed_count() const noexcept
{
	return placeables_.bed_count();
}

std::vector<const decoration::Placeable *> Map::get_all_placeables() const
{
	return placeables_.get_all();
}

bool Map::remove_placeable(const core::PlaceableId id) noexcept
{
	const bool removed = placeables_.remove(id);
	if (removed) {
		++layout_revision_;
	}
	return removed;
}

bool Map::assign_bed(const core::PlayerId player_id,
		     const core::PlaceableId bed_id)
{
	return placeables_.assign_bed(player_id, bed_id);
}

bool Map::assign_available_bed(const core::PlayerId player_id)
{
	return placeables_.assign_available_bed(player_id);
}

decoration::Bed *Map::find_bed(const core::PlayerId player_id) noexcept
{
	return placeables_.find_bed(player_id);
}

const decoration::Bed *
Map::find_bed(const core::PlayerId player_id) const noexcept
{
	return placeables_.find_bed(player_id);
}

std::optional<math::Coordinate>
Map::get_spawn_position(const core::PlayerId id) const noexcept
{
	const decoration::Bed *bed = find_bed(id);
	if (bed == nullptr) {
		return std::nullopt;
	}
	return bed->get_spawn_position();
}

std::optional<math::Coordinate> Map::find_default_spawn() const noexcept
{
	if (tiles_.empty()) {
		return std::nullopt;
	}

	const math::Coordinate center{ width_ / 2, height_ / 2 };
	if (is_walkable(center)) {
		return center;
	}

	for (int y = 0; y < height_; ++y) {
		for (int x = 0; x < width_; ++x) {
			const math::Coordinate coordinate{ x, y };
			if (is_walkable(coordinate)) {
				return coordinate;
			}
		}
	}
	return std::nullopt;
}

std::size_t Map::index(const math::Coordinate c) const noexcept
{
	return static_cast<std::size_t>(c.y) * width_ + c.x;
}
} // namespace domain::world
