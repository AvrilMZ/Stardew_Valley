#ifndef EDITOR_ASSET_UTILS_H_
#define EDITOR_ASSET_UTILS_H_

#include <QString>
#include "utils.h"

/*
 * Utilidades para identificar y nombrar las opciones del catálogo.
 */
class AssetUtils {
    public:
	/*
	 * Devuelve una clave estable que identifica una opción.
	 */
	static QString key(const TileOption &option);

	/*
	 * Devuelve el nombre legible de una categoría.
	 */
	static QString category_name(TileCategory category);
};

#endif // EDITOR_ASSET_UTILS_H_
