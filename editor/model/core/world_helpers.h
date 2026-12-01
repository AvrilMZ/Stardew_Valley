#ifndef EDITOR_WORLD_HELPERS_H_
#define EDITOR_WORLD_HELPERS_H_

#include <optional>
#include <utility>
#include "map.h"

/*
 * Utilidades usadas al configurar los portales del mundo.
 */
class WorldHelpers {
    public:
	/*
	 * Busca un tile vecino caminable junto a la posición dada.
	 */
	static std::optional<std::pair<int, int> >
	walkable_neighbor(const Map &map, int x, int y);

	/*
	 * Conserva los portales hacia la granja al limpiar un mapa.
	 */
	static void keep_farm_markers(Map &map);
};

#endif // EDITOR_WORLD_HELPERS_H_
