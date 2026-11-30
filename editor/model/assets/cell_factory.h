#ifndef EDITOR_CELL_FACTORY_H_
#define EDITOR_CELL_FACTORY_H_

#include <vector>
#include "sprite_sheet.h"
#include "utils.h"

/*
 * Construye las celdas de colisión de un tile a partir de su región.
 */
class CellFactory {
    public:
	/*
	 * Indica si una celda es sólida según su tipo de colisión.
	 */
	static bool is_solid(const Collision &collision, bool intersects);

	/*
	 * Genera las celdas que cubre un sprite y sus propiedades.
	 */
	static std::vector<TileCell> generate(const TileMetadata &metadata,
					      const SpriteRegion &region,
					      const Collision &collision);
};

#endif // EDITOR_CELL_FACTORY_H_
