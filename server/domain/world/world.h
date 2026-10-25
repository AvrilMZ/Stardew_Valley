//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_WORLD_H
#define STARDEW_VALLEY_WORLD_H
#include "map.h"
#include "map_position.h"
#include "server/domain/player/player.h"

#include <chrono>
#include <memory>

namespace domain::world
{
class World {
public:
	World() = default;

	void add_map(std::unique_ptr<Map> map);

	[[nodiscard]] Map* find_map(core::MapId id) noexcept;
	[[nodiscard]] const Map* find_map(core::MapId id) const noexcept;
	[[nodiscard]] std::size_t map_count() const noexcept;

	[[nodiscard]] bool is_walkable(const MapPosition& position) const noexcept;

	void add_player(core::PlayerId id, std::string_view name);

	void update(std::chrono::milliseconds dt);

private:
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player>> players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map>> maps_;

	std::optional<MapPosition> find_spawn_for(core::PlayerId id) const;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
