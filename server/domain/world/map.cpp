//
// Created by avril on 13/10/26.
//

#include "map.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace domain::world
{
Map::Map(const core::MapId &id, const std::string &name, const int width,
	 const int height, const MapType type)
	: id_(id)
	, name_(name)
	, width_(width)
	, height_(height)
	, type_(type)
{
	if (width <= 0 || height <= 0) {
		throw std::invalid_argument(
			"Las dimensiones del mapa deben ser mayores que cero");
	}

	const std::size_t tile_count = static_cast<std::size_t>(width) *
				       static_cast<std::size_t>(height);
	tiles_.resize(tile_count);
	overlays_.resize(tile_count);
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
	return t != nullptr && t->properties.walkable && !is_blocked(c);
}

bool Map::can_till(const math::Coordinate c) const noexcept
{
	const Tile *t = tile_at(c);
	return is_farm() && t != nullptr && t->properties.tillable &&
	       !t->tilled && !t->crop.has_value();
}

bool Map::till(const math::Coordinate c) noexcept
{
	if (!can_till(c)) {
		return false;
	}

	Tile &tile = tiles_[index(c)];
	tile.tilled = true;
	tile.properties.tillable = false;
	tile.properties.plantable = true;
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
	if (element.type == MapElementType::Cabin) {
		cabin_indices_.push_back(elements_.size());
	}
	if (element.collidable) {
		collidables_.push_back(element);
	}
	elements_.push_back(std::move(element));
}

const std::vector<MapElement> &Map::get_elements() const noexcept
{
	return elements_;
}

const std::vector<MapElement> &Map::get_collidables() const noexcept
{
	return collidables_;
}

bool Map::is_blocked(const math::Coordinate c) const noexcept
{
	return std::ranges::any_of(collidables_,
			   [c](const MapElement &element) {
				   return element.occupies(c);
			   });
}

int Map::get_cabin_count() const noexcept
{
	return static_cast<int>(cabin_indices_.size());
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
		    element.occupies(c) && element.target.has_value()) {
			return element.target;
		}
	}
	return std::nullopt;
}

bool Map::assign_available_cabin(const core::PlayerId player_id) noexcept
{
	if (get_cabin_index(player_id).has_value()) {
		return true;
	}

	for (const std::size_t index : cabin_indices_) {
		const bool used = std::ranges::any_of(cabin_of_player_,
					      [index](const auto &entry) {
						      return entry.second ==
							     index;
					      });
		if (!used) {
			cabin_of_player_[player_id] = index;
			return true;
		}
	}
	return false;
}

std::optional<std::size_t>
Map::get_cabin_index(const core::PlayerId player_id) const noexcept
{
	const auto it = cabin_of_player_.find(player_id);
	if (it == cabin_of_player_.end()) {
		return std::nullopt;
	}
	return it->second;
}

bool Map::add_placeable(std::unique_ptr<decoration::Placeable> placeable)
{
	if (placeable == nullptr) {
		return false;
	}

	const core::PlaceableId id = placeable->get_id();
	if (placeables_.contains(id)) {
		return false;
	}

	// Comprueba el tipo antes de transferir la propiedad del objeto.
	const bool is_bed = dynamic_cast<const decoration::Bed *>(
				    placeable.get()) != nullptr;
	placeables_.emplace(id, std::move(placeable));
	if (is_bed) {
		bed_ids_.push_back(id);
	}
	return true;
}

decoration::Placeable *Map::find_placeable(const core::PlaceableId id) noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return nullptr;
	}
	return it->second.get();
}

const decoration::Placeable *
Map::find_placeable(const core::PlaceableId id) const noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return nullptr;
	}
	return it->second.get();
}

std::size_t Map::placeable_count() const noexcept
{
	return placeables_.size();
}

std::size_t Map::bed_count() const noexcept
{
	return bed_ids_.size();
}

std::vector<const decoration::Placeable *> Map::get_all_placeables() const
{
	std::vector<const decoration::Placeable *> result;
	result.reserve(placeables_.size()); // Evito reallocs
	for (const auto &entry : placeables_) {
		result.push_back(entry.second.get());
	}
	return result;
}

bool Map::remove_placeable(const core::PlaceableId id) noexcept
{
	const auto it = placeables_.find(id);
	if (it == placeables_.end()) {
		return false;
	}

	const bool is_bed =
		dynamic_cast<const decoration::Bed *>(it->second.get()) != nullptr;
	placeables_.erase(it);
	if (is_bed) {
		std::erase(bed_ids_, id);
		// Elimina las asociaciones de jugadores con esta cama.
		for (auto bed_it = bed_of_player_.begin();
		     bed_it != bed_of_player_.end();) {
			if (bed_it->second == id) {
				bed_it = bed_of_player_.erase(bed_it);
			} else {
				++bed_it;
			}
		     }
	}
	return true;
}

bool Map::assign_bed(const core::PlayerId player_id,
		     const core::PlaceableId bed_id)
{
	const auto it = placeables_.find(bed_id);
	if (it == placeables_.end()) {
		return false;
	}

	auto *bed = dynamic_cast<decoration::Bed *>(it->second.get());
	if (bed == nullptr) {
		return false;
	}

	if (bed->is_assigned() && bed->get_owner() != player_id) {
		return false;
	}

	bed->assign_owner(player_id);
	bed_of_player_[player_id] = bed_id;
	return true;
}

bool Map::assign_available_bed(const core::PlayerId player_id)
{
	if (find_bed(player_id) != nullptr) {
		return true;
	}

	for (const core::PlaceableId bed_id : bed_ids_) {
		const decoration::Placeable *placeable = find_placeable(bed_id);
		const auto *bed =
			dynamic_cast<const decoration::Bed *>(placeable);
		if (bed != nullptr && !bed->is_assigned()) {
			return assign_bed(player_id, bed_id);
		}
	}
	return false;
}

decoration::Bed *Map::find_bed(const core::PlayerId player_id) noexcept
{
	const auto bed_it = bed_of_player_.find(player_id);
	if (bed_it == bed_of_player_.end()) {
		return nullptr;
	}

	const auto placeable_it = placeables_.find(bed_it->second);
	if (placeable_it == placeables_.end()) {
		return nullptr;
	}
	return dynamic_cast<decoration::Bed *>(placeable_it->second.get());
}

const decoration::Bed *
Map::find_bed(const core::PlayerId player_id) const noexcept
{
	const auto bed_it = bed_of_player_.find(player_id);
	if (bed_it == bed_of_player_.end()) {
		return nullptr;
	}

	const auto placeable_it = placeables_.find(bed_it->second);
	if (placeable_it == placeables_.end()) {
		return nullptr;
	}
	return dynamic_cast<const decoration::Bed *>(
		placeable_it->second.get());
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
