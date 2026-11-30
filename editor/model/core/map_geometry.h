#ifndef EDITOR_MAP_GEOMETRY_H_
#define EDITOR_MAP_GEOMETRY_H_

#include "utils.h"

/*
 * Cálculos geométricos compartidos por las operaciones del mapa.
 */
class MapGeometry {
    public:
	/*
	 * Devuelve cuántas celdas ocupa una medida en píxeles.
	 */
	static int cells_for(int pixels);

	/*
	 * Indica si una entidad ocupa la celda (x, y).
	 */
	static bool covers(const MapEntity &entity, int x, int y);

	/*
	 * Devuelve el rectángulo de celdas que ocupa la base de un sprite.
	 */
	static void base_rect(const Tile &tile, int place_x, int place_y,
			      int &x, int &y, int &width, int &height);
};

#endif // EDITOR_MAP_GEOMETRY_H_
