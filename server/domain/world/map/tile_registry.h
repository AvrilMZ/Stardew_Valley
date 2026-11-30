//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_TILE_REGISTRY_H
#define STARDEW_VALLEY_TILE_REGISTRY_H

#include "tile.h"

#include <unordered_map>

namespace domain::world
{
class TileRegistry {
    public:
	TileRegistry() = default;

	void add(core::VisualTileId id, TileProperties properties);

	[[nodiscard]] const TileProperties *
	find(core::VisualTileId id) const noexcept;

	TileRegistry(const TileRegistry &) = delete;
	TileRegistry &operator=(const TileRegistry &) = delete;

    private:
	std::unordered_map<core::VisualTileId, TileProperties> props_;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_TILE_REGISTRY_H
