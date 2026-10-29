//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_COORDINATE_H
#define STARDEW_VALLEY_COORDINATE_H

namespace math
{
struct Coordinate {
	int x = 0;
	int y = 0;

	Coordinate() = default;

	Coordinate(const int coord_x, const int coord_y)
		: x(coord_x)
		, y(coord_y)
	{
	}

	bool operator==(const Coordinate &) const = default;
};

} // namespace math

#endif //STARDEW_VALLEY_COORDINATE_H
