//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_MOVE_DTO_H
#define STARDEW_VALLEY_MOVE_DTO_H
#include "common/math/coordinate.h"
#include "server/core/types.h"

namespace infrastructure::dto
{
struct MoveDto {
	core::PlayerId id;
	math::Coordinate target;
};
} // namespace infrastructure::dto

#endif //STARDEW_VALLEY_MOVE_DTO_H
