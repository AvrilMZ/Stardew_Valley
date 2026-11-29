//
// Implementación de las conversiones entre tiles y unidades del mundo.
//

#include "tile_units.h"

#include "common/config.h"

namespace domain::world
{
math::Coordinate TileUnits::origin(const math::Coordinate &tile) noexcept
{
	return math::Coordinate{ tile.x * UNITS_PER_TILE,
				 tile.y * UNITS_PER_TILE };
}

math::Coordinate TileUnits::first(const math::Coordinate &units) noexcept
{
	return math::Coordinate{ floor_div(units.x, UNITS_PER_TILE),
				 floor_div(units.y, UNITS_PER_TILE) };
}

math::Coordinate TileUnits::last(const math::Coordinate &units) noexcept
{
	return math::Coordinate{
		floor_div(units.x + UNITS_PER_TILE - 1, UNITS_PER_TILE),
		floor_div(units.y + UNITS_PER_TILE - 1, UNITS_PER_TILE)
	};
}

math::Coordinate TileUnits::containing(const math::Coordinate &units) noexcept
{
	return math::Coordinate{
		floor_div(units.x + UNITS_PER_TILE / 2, UNITS_PER_TILE),
		floor_div(units.y + UNITS_PER_TILE / 2, UNITS_PER_TILE)
	};
}

bool TileUnits::covers(const math::Coordinate &units,
		       const math::Coordinate &tile) noexcept
{
	const math::Coordinate from = first(units);
	const math::Coordinate to = last(units);
	return tile.x >= from.x && tile.x <= to.x && tile.y >= from.y &&
	       tile.y <= to.y;
}

bool TileUnits::overlaps(const math::Coordinate &units,
			 const math::Coordinate &other_units) noexcept
{
	const int dx = units.x - other_units.x;
	const int dy = units.y - other_units.y;
	return dx > -UNITS_PER_TILE && dx < UNITS_PER_TILE &&
	       dy > -UNITS_PER_TILE && dy < UNITS_PER_TILE;
}

bool TileUnits::at_start(const math::Coordinate &units) noexcept
{
	return units.x % UNITS_PER_TILE == 0 && units.y % UNITS_PER_TILE == 0;
}

int TileUnits::floor_div(const int value, const int divisor) noexcept
{
	const int ajuste = (value % divisor != 0) && (value < 0);
	return value / divisor - ajuste;
}
} // namespace domain::world
