//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_WORLD_H
#define STARDEW_VALLEY_WORLD_H
#include "map.h"
#include "map_position.h"
#include "server/domain/player/player.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace domain::world
{
class World {
public:
	explicit World(double move_speed_tiles_per_second = 4.0);

	void add_map(std::unique_ptr<Map> map);

	[[nodiscard]] Map* find_map(core::MapId id) noexcept;
	[[nodiscard]] const Map* find_map(core::MapId id) const noexcept;
	[[nodiscard]] std::size_t map_count() const noexcept;

	[[nodiscard]] bool is_walkable(const MapPosition& position) const noexcept;

	[[nodiscard]] player::Player* add_player(core::PlayerId id,
						 std::string_view name);
	void remove_player(core::PlayerId id);
	[[nodiscard]] player::Player* find_player(core::PlayerId id) noexcept;
	[[nodiscard]] const player::Player*
	find_player(core::PlayerId id) const noexcept;
	[[nodiscard]] std::vector<player::Player*> all_players();

	void update(std::chrono::duration<double> dt);

	World(const World &) = delete;
	World &operator=(const World &) = delete;

private:
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player>> players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map>> maps_;
	std::unordered_map<core::PlayerId, double> move_accumulators_;
	double seconds_per_tile_{ 1.0 };

	[[nodiscard]] std::optional<MapPosition>
	find_spawn_for(core::PlayerId id) const;
	[[nodiscard]] static math::Coordinate
	direction_offset(core::Direction direction) noexcept;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
