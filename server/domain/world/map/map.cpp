#include "map.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "common/config.h"
#include "tile_units.h"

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
	blocked_cells_.resize(tile_count);
}

math::Coordinate Map::coordinate_at(const std::size_t index) const noexcept
{
	return math::Coordinate{
		static_cast<int>(index % static_cast<std::size_t>(width_)),
		static_cast<int>(index / static_cast<std::size_t>(width_))
	};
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
	if (t == nullptr || !t->properties.walkable ||
	    minerals_.contains(index(c))) {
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

	const math::Coordinate first = TileUnits::first(units);
	const math::Coordinate last = TileUnits::last(units);

	for (int y = first.y; y <= last.y; ++y) {
		for (int x = first.x; x <= last.x; ++x) {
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
	       t->properties.tillable && !t->tilled &&
	       !crops_.contains(index(c)) && !is_blocked(c);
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
	       !crops_.contains(index(c));
}

bool Map::plant(const math::Coordinate c, farming::Crop crop)
{
	if (!can_plant(c)) {
		return false;
	}

	crops_.insert_or_assign(index(c), std::move(crop));
	return true;
}

farming::Crop *Map::crop_at(const math::Coordinate c) noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}

	const auto it = crops_.find(index(c));
	if (it == crops_.end()) {
		return nullptr;
	}
	return &it->second;
}

const farming::Crop *Map::crop_at(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}

	const auto it = crops_.find(index(c));
	if (it == crops_.end()) {
		return nullptr;
	}
	return &it->second;}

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
		crops_.erase(index(c));
	}
	return result;
}

void Map::advance_crops() noexcept
{
	for (auto &[index, crop] : crops_) {
		(void)index;
		crop.advance_day();
	}
}

std::vector<math::Coordinate> Map::crop_positions() const
{
	std::vector<math::Coordinate> positions;
	positions.reserve(crops_.size());
	for (const auto &[index, crop] : crops_) {
		(void)crop;
		positions.push_back(coordinate_at(index));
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

	const auto it = minerals_.find(index(c));
	return it == minerals_.end() ? nullptr : &it->second;
}

bool Map::can_place_mineral(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return t != nullptr && t->properties.walkable && !t->tilled &&
	       !crops_.contains(index(c)) && !minerals_.contains(index(c)) &&
	       !is_blocked(c) && !portal_at(c).has_value();
}

bool Map::place_mineral(const math::Coordinate c,
			mining::MineralNode node) noexcept
{
	if (!can_place_mineral(c)) {
		return false;
	}

	minerals_.insert_or_assign(index(c), node);
	return true;
}

bool Map::hit_mineral(const math::Coordinate c,
		      const std::int32_t damage) noexcept
{
	if (!in_bounds(c) || damage <= 0) {
		return false;
	}

	const auto it = minerals_.find(index(c));
	if (it == minerals_.end()) {
		return false;
	}

	it->second.hits_remaining -= damage;
	if (it->second.hits_remaining <= 0) {
		minerals_.erase(it);
	}
	return true;
}

std::vector<math::Coordinate> Map::mineral_positions() const
{
	std::vector<math::Coordinate> positions;
	positions.reserve(minerals_.size());
	for (const auto &[index, mineral] : minerals_) {
		(void)mineral;
		positions.push_back(coordinate_at(index));
	}
	return positions;
}

void Map::clear_minerals() noexcept
{
	minerals_.clear();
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

	overlays_.insert_or_assign(index(c), t);
}

bool Map::has_overlay(const math::Coordinate c) const noexcept
{
	return in_bounds(c) && overlays_.contains(index(c));
}

const Tile *Map::get_overlay_at(const math::Coordinate c) const noexcept
{
	if (!in_bounds(c)) {
		return nullptr;
	}
	const auto it = overlays_.find(index(c));
	return it == overlays_.end() ? nullptr : &it->second;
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
	tile.properties.tillable = tile.properties.tillable &&
				   properties.tillable;
	tile.properties.plantable = tile.properties.plantable &&
				    properties.plantable;
	tile.properties.interactable = tile.properties.interactable ||
				       properties.interactable;
	tile.properties.spawn_zone = tile.properties.spawn_zone ||
				     properties.spawn_zone;
	tile.properties.mineral_zone = tile.properties.mineral_zone ||
				       properties.mineral_zone;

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

bool Map::has_element_type(const MapElementType type) const noexcept
{
	// cppcheck-suppress useStlAlgorithm
	for (const MapElement &element : elements_) {
		if (element.type == type) {
			return true;
		}
	}
	return false;
}

float Map::bed_area_distance(const math::Coordinate bed_position,
			     const math::Coordinate target) const noexcept
{
	for (const MapElement &element : elements_) {
		if (element.type == MapElementType::Bed &&
		    element.position == bed_position) {
			return element.distance_to(target);
		}
	}
	return bed_position.distance_to(target);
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
	       !crops_.contains(index(c)) && !minerals_.contains(index(c)) &&
	       !is_blocked(c) && !portal_at(c).has_value() &&
	       !has_element_at(c) && placeable_at(c) == nullptr;
}

const decoration::Placeable *
Map::placeable_at(const math::Coordinate c) const noexcept
{
	for (const decoration::Placeable *placeable : placeables_.get_all()) {
		if (placeable->get_position().coordinate == c) {
			return placeable;
		}
	}
	return nullptr;
}

bool Map::has_element_at(const math::Coordinate c) const noexcept
{
	return std::ranges::find(elements_, c, &MapElement::position) !=
	       elements_.end();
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

std::size_t Map::index(const math::Coordinate c) const noexcept
{
	return static_cast<std::size_t>(c.y) * width_ + c.x;
}
} // namespace domain::world
