//
// Created by avril on 13/10/26.
//

#include "map.h"
#include <algorithm>

namespace domain::world
{
Map::Map(const core::MapId &id, const std::string &name, const int width,
	 const int height)
	: id_(id)
	, name_(name)
	, width_(width)
	, height_(height)
{
}

core::MapId Map::get_id() const noexcept {
	return id_;
}

std::string_view Map::get_name() const noexcept {
	return name_;
}

int Map::get_width() const noexcept {
	return width_;
}

int Map::get_height() const noexcept {
	return height_;
}

bool Map::in_bounds(const math::Coordinate c) const noexcept {
	return c.x >= 0 && c.x < width_ && c.y >= 0 && c.y < height_;
}

const Tile* Map::tile_at(const math::Coordinate c) const noexcept {
	if (!in_bounds(c)) {
		return nullptr;
	}
	return &tiles_[index(c)];
}

bool Map::is_walkable(const math::Coordinate c) const noexcept {
	const auto* t = tile_at(c);
	return t != nullptr && t->properties.walkable;
}

void Map::set_tile(const math::Coordinate c, const Tile t) {
	if (!in_bounds(c)) {
		return;
	}
	tiles_[index(c)] = t;
}

std::optional<math::Coordinate> Map::get_spawn_position(const core::PlayerId id) const noexcept
{
	if (const auto it = bed_of_player_.find(id); it != bed_of_player_.end()) {
		const auto* placeable = placeables_.at(it->second).get();
		// Si es `Bed` tengo get_spawn_position; si no no hay spawn
		if (const auto* bed = dynamic_cast<const decoration::Bed*>(placeable)) {
			return bed->get_spawn_position();
		}
	}
	return std::nullopt;
}

std::size_t Map::index(const math::Coordinate c) const noexcept {
	return static_cast<std::size_t>(c.y) * width_ + c.x;
}
} // namespace domain::world