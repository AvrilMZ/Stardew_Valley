#include "cell_factory.h"

bool CellFactory::is_solid(const Collision &collision, const bool intersects)
{
	bool solid = false;
	switch (collision.coll_type) {
	case CollisionType::NONE:
		solid = false;
		break;
	case CollisionType::CELL:
	case CollisionType::FULL:
		solid = true;
		break;
	case CollisionType::BASE:
	case CollisionType::TOP:
		solid = intersects;
		break;
	}
	return solid;
}

std::vector<TileCell> CellFactory::generate(const TileMetadata &metadata,
					    const SpriteRegion &region,
					    const Collision &collision)
{
	std::vector<TileCell> cells;
	const int columns = (region.width + TILE_SIZE - 1) / TILE_SIZE;
	const int rows = (region.height + TILE_SIZE - 1) / TILE_SIZE;
	for (int row = 0; row < rows; ++row) {
		for (int col = 0; col < columns; ++col) {
			TileCell cell;
			cell.offset_x = col * TILE_SIZE;
			cell.offset_y = row * TILE_SIZE;
			cell.width = TILE_SIZE;
			if (region.width - cell.offset_x < cell.width) {
				cell.width = region.width - cell.offset_x;
			}
			cell.height = TILE_SIZE;
			if (region.height - cell.offset_y < cell.height) {
				cell.height = region.height - cell.offset_y;
			}
			cell.properties = metadata.properties;
			const int collision_left =
				collision.offset_x * TILE_SIZE;
			const int collision_top =
				collision.offset_y * TILE_SIZE;
			const int collision_right =
				(collision.offset_x + collision.footprint_w) *
				TILE_SIZE;
			const int collision_bottom =
				(collision.offset_y + collision.footprint_h) *
				TILE_SIZE;
			const int cell_right = cell.offset_x + cell.width;
			const int cell_bottom = cell.offset_y + cell.height;
			const bool intersects =
				cell.offset_x < collision_right &&
				cell_right > collision_left &&
				cell.offset_y < collision_bottom &&
				cell_bottom > collision_top;
			bool solid = false;
			if (collision.is_solid) {
				solid = is_solid(collision, intersects);
			}
			cell.properties.walkable =
				metadata.properties.walkable && !solid;
			cells.push_back(cell);
		}
	}
	return cells;
}
