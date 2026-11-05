//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_TYPES_H
#define STARDEW_VALLEY_TYPES_H
#include "strong_id.h"

#include <cstdint>
#include <string>

namespace core
{
struct MatchTag {};
struct PlayerTag {};
struct MapTag {};
struct VisualTileTag {};
struct PlaceableTag {};
struct ItemTag {};

using MatchId = StrongId<MatchTag, std::uint32_t>;
using PlayerId = StrongId<PlayerTag, std::uint16_t>;
using MapId = StrongId<MapTag, std::uint16_t>;
using VisualTileId = StrongId<VisualTileTag, std::uint16_t>;
using PlaceableId = StrongId<PlaceableTag, std::uint32_t>;
using ItemId = StrongId<ItemTag, std::string>;

enum class Direction : std::uint8_t {
	North,
	South,
	East,
	West,
};
} // namespace core

#endif //STARDEW_VALLEY_TYPES_H
