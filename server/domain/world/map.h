//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_MAP_H
#define STARDEW_VALLEY_MAP_H
#include "tile.h"
#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/decoration/bed.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace domain::world
{
class Map {
    public:
	Map(const core::MapId &id, const std::string &name, int width,
	    int height);

	[[nodiscard]] core::MapId get_id() const noexcept;
	[[nodiscard]] std::string_view get_name() const noexcept;
	[[nodiscard]] int get_width() const noexcept;
	[[nodiscard]] int get_height() const noexcept;

	[[nodiscard]] bool in_bounds(math::Coordinate c) const noexcept;
	[[nodiscard]] const Tile *tile_at(math::Coordinate c) const noexcept;
	[[nodiscard]] bool is_walkable(math::Coordinate c) const noexcept;

	void set_tile(math::Coordinate c, Tile t);

	/**
	 * @brief Agrega un objeto colocable al mapa.
	 *
	 * @return false si el objeto es nulo o ya existe un placeable con su ID.
	 */
	[[nodiscard]] bool
	add_placeable(std::unique_ptr<decoration::Placeable> placeable);

	[[nodiscard]] decoration::Placeable *
	find_placeable(core::PlaceableId id) noexcept;
	[[nodiscard]] const decoration::Placeable *
	find_placeable(core::PlaceableId id) const noexcept;

	[[nodiscard]] std::size_t placeable_count() const noexcept;

	/**
	 * @brief Asigna una cama del mapa a un jugador.
	 *
	 * @return false si el placeable no existe o no es una cama.
	 */
	[[nodiscard]] bool assign_bed(core::PlayerId player_id,
				      core::PlaceableId bed_id);

	[[nodiscard]] decoration::Bed *
	find_bed(core::PlayerId player_id) noexcept;
	[[nodiscard]] const decoration::Bed *
	find_bed(core::PlayerId player_id) const noexcept;

	std::optional<math::Coordinate>
	get_spawn_position(core::PlayerId id) const noexcept;
	[[nodiscard]] std::optional<math::Coordinate>
	find_default_spawn() const noexcept;

	Map(const Map &) = delete;
	Map &operator=(const Map &) = delete;

    private:
	core::MapId id_;
	std::string name_;
	int width_;
	int height_;
	std::vector<Tile> tiles_;
	std::unordered_map<core::PlayerId, core::PlaceableId>
		bed_of_player_; // spawn_points
	std::unordered_map<core::PlaceableId,
			   std::unique_ptr<decoration::Placeable> >
		placeables_;

	[[nodiscard]] std::size_t index(math::Coordinate c) const noexcept;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_MAP_H
