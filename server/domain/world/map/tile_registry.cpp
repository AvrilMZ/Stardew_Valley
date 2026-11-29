//
// Created by avril on 13/10/26.
//
#include "tile_registry.h"

namespace domain::world
{
void TileRegistry::add(const core::VisualTileId id,
		       const TileProperties properties)
{
	props_[id] = properties;
}

const TileProperties *
TileRegistry::find(const core::VisualTileId id) const noexcept
{
	const std::unordered_map<core::VisualTileId,
				 TileProperties>::const_iterator it =
		props_.find(id);
	if (it != props_.end()) {
		return &it->second;
	}
	return nullptr;
}
} // namespace domain::world