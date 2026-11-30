#ifndef EDITOR_CATEGORY_CATALOG_H_
#define EDITOR_CATEGORY_CATALOG_H_

#include <optional>
#include <QStringList>
#include "utils.h"

/*
 * Catálogo de categorías de assets por zona.
 */
class CategoryCatalog {
    public:
	/*
	 * Devuelve las categorías disponibles en una zona del mundo.
	 */
	static QStringList for_zone(MapType zone);

	/*
	 * Convierte el nombre visible de una categoría a su TileCategory.
	 */
	static std::optional<TileCategory> from_name(const QString &name);
};

#endif // EDITOR_CATEGORY_CATALOG_H_
