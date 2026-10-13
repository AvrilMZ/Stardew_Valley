//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_TYPES_H
#define STARDEW_VALLEY_TYPES_H
#include "strong_id.h"

#include <cstdint>

namespace core
{
struct PlayerTag {};

using PlayerId = StrongId<PlayerTag, std::uint16_t>;
} // namespace core

#endif //STARDEW_VALLEY_TYPES_H
