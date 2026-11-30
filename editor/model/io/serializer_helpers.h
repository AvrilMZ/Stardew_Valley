#ifndef EDITOR_SERIALIZER_HELPERS_H_
#define EDITOR_SERIALIZER_HELPERS_H_

#include "map.h"

#include <string>
#include <vector>
#include <QString>
#include <toml++/toml.hpp>
#include "sprite_sheet.h"
#include "utils.h"

/*
 * Conversiones entre los tipos del editor y su representación TOML.
 */
class SerializerHelpers {
    public:
	/*
	 * Obtiene el ID de hoja compartido de una ruta de asset.
	 */
	static int asset_id_from_path(const QString &path);

	/*
	 * Recupera la ruta de asset de una hoja compartida.
	 */
	static QString asset_path_from_id(int id);

	/*
	 * Convierte un EntityType a texto.
	 */
	static std::string entity_type_to_string(EntityType type);

	/*
	 * Convierte texto a EntityType.
	 */
	static EntityType string_to_entity_type(const std::string &value);

	/*
	 * Convierte un PortalType a texto.
	 */
	static std::string portal_type_to_string(PortalType type);

	/*
	 * Convierte texto a PortalType.
	 */
	static PortalType string_to_portal_type(const std::string &value);

	/*
	 * Convierte un NPCName a texto.
	 */
	static std::string npc_name_to_string(NPCName name);

	/*
	 * Convierte texto a NPCName.
	 */
	static NPCName string_to_npc_name(const std::string &value);

	/*
	 * Convierte un SpawnType a texto.
	 */
	static std::string spawn_type_to_string(SpawnType type);

	/*
	 * Convierte texto a SpawnType.
	 */
	static SpawnType string_to_spawn_type(const std::string &value);

	/*
	 * Convierte un MapType a texto.
	 */
	static std::string map_type_to_string(MapType type);

	/*
	 * Convierte texto a MapType.
	 */
	static MapType string_to_map_type(const std::string &value);

	/*
	 * Escribe las propiedades de un tile en una tabla TOML.
	 */
	static void add_properties(toml::table &table,
				  const TileProperties &properties);

	/*
	 * Convierte un tile en una tabla TOML.
	 */
	static toml::table tile_to_toml(const Tile &tile, int x, int y);

	/*
	 * Convierte una celda en una tabla TOML.
	 */
	static toml::table cell_to_toml(const Cell &cell);

	/*
	 * Convierte una entidad en una tabla TOML.
	 */
	static toml::table entity_to_toml(const MapEntity &entity,
					const SpriteSheet &sheet);

	/*
	 * Expande las celdas que ocupa un tile.
	 */
	static std::vector<Cell> expand_cells(const Tile &tile, int x, int y,
					     const SpriteSheet &sheet);

	/*
	 * Lee las propiedades de un tile desde TOML.
	 */
	static TileProperties properties_from_toml(const toml::table &data);

	/*
	 * Lee un tile desde TOML.
	 */
	static Tile tile_from_toml(const toml::table &data, TileLayer layer);

	/*
	 * Convierte un mapa completo en una tabla TOML.
	 */
	static toml::table map_to_toml(const Map &map, const SpriteSheet &sheet);

	/*
	 * Carga un mapa desde una tabla TOML.
	 */
	static void load_map(const toml::table &data, Map &map,
			    const SpriteSheet &sheet);
};

#endif // EDITOR_SERIALIZER_HELPERS_H_
