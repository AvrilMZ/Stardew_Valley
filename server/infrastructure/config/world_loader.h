#ifndef STARDEW_VALLEY_WORLD_LOADER_H
#define STARDEW_VALLEY_WORLD_LOADER_H

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <toml++/toml.hpp>

#include "server/domain/world/world.h"

namespace infrastructure::config
{
/**
 * @brief Carga un mundo desde el TOML que genera el editor.
 *
 * El formato se asume válido
 */
class TomlWorldLoader {
    public:
	TomlWorldLoader() = default;

	/**
	 * @brief Arma el mundo a partir de un TOML ya leído.
	 *
	 * @pre `root` debe corresponder a un archivo de mundo del editor.
	 * @param world Mundo destino; se reemplazan todos sus mapas.
	 * @param root Tabla raíz del documento TOML del editor.
	 */
	void load(domain::world::World &world, const toml::table &root) const;

	/**
	 * @brief Lee el archivo TOML del editor y arma el mundo a partir de él.
	 *
	 * @param world Mundo destino; se reemplazan todos sus mapas.
	 * @param path Ruta al archivo .toml del mundo.
	 * @throws toml::parse_error si el archivo no es un TOML válido.
	 */
	void load(domain::world::World &world, const std::string &path) const;

	TomlWorldLoader(const TomlWorldLoader &) = delete;
	TomlWorldLoader &operator=(const TomlWorldLoader &) = delete;

    private:
	using MapIds = std::unordered_map<std::string, core::MapId>;

	/**
	 * @brief Referencia a una entrada de `home_interiors`.
	 */
	struct HomeSpec {
		const toml::table *data;
		std::string name;
	};

	/**
	 * @brief Datos comunes a la construcción de un mapa.
	 */
	struct MapSpec {
		core::MapId id;
		std::string name;
		domain::world::MapType type;
		int cavern_level{ 0 };
	};

	/**
	 * @brief Lee las coordenadas `x` e `y` de una tabla.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con las claves `x` e `y`.
	 * @return La coordenada resultante.
	 */
	static math::Coordinate get_coordinate(const toml::table &table);

	/**
	 * @brief Lee las propiedades de una celda o tesela.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con las banderas de propiedades.
	 * @return Las propiedades resultantes, en `false` si faltan.
	 */
	static TileProperties parse_properties(const toml::table &table);

	/**
	 * @brief Construye una tesela a partir de una tabla TOML.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con los campos gráficos y de propiedades.
	 * @return La tesela resultante.
	 */
	static domain::world::Tile parse_tile(const toml::table &table);

	/**
	 * @brief Traduce el tipo textual de una entidad.
	 *
	 * @param value Valor leído del campo `type`.
	 * @return El tipo de elemento de mapa, `Generic` si no se reconoce.
	 */
	static domain::world::MapElementType
	parse_entity_type(std::string_view value);

	/**
	 * @brief Reúne las definiciones de interiores de casa del documento.
	 *
	 * @pre `root` debe ser una tabla TOML válida.
	 * @param root Tabla raíz del TOML.
	 * @return Las definiciones encontradas, priorizando `home_interiors`.
	 */
	static std::vector<HomeSpec> read_home_specs(const toml::table &root);

	/**
	 * @brief Reúne los niveles de caverna del documento.
	 *
	 * @pre `root` debe ser una tabla TOML válida.
	 * @param root Tabla raíz del TOML.
	 * @return Punteros prestados a cada tabla de `cavern_levels`.
	 */
	static std::vector<const toml::table *>
	read_cavern_levels(const toml::table &root);

	/**
	 * @brief Resuelve el destino de un portal al ID de mapa correspondiente.
	 *
	 * @param destination_map Nombre del mapa destino.
	 * @param destination_level Nivel de caverna destino, si aplica.
	 * @param destination_cabin Número de cabaña destino, si aplica.
	 * @param map_ids Tabla de nombres a IDs ya resueltos.
	 * @return El ID del mapa, o `nullopt` si el destino no existe.
	 */
	static std::optional<core::MapId>
	resolve_portal_target(std::string_view destination_map,
			      int destination_level, int destination_cabin,
			      const MapIds &map_ids);

	/**
	 * @brief Agrega las celdas declaradas en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `cells`.
	 * @param map Mapa destino.
	 */
	static void add_cells(const toml::table &table,
			      domain::world::Map &map);

	/**
	 * @brief Agrega las paredes declaradas en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `walls`.
	 * @param map Mapa destino.
	 */
	static void add_walls(const toml::table &table,
			      domain::world::Map &map);

	/**
	 * @brief Agrega las capas superpuestas declaradas en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `overlays`.
	 * @param map Mapa destino.
	 */
	static void add_overlays(const toml::table &table,
				 domain::world::Map &map);

	/**
	 * @brief Lee el identificador de un NPC desde una de sus claves posibles.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla del NPC.
	 * @param key Clave a consultar.
	 * @return El ID normalizado, o `nullopt` si la clave está ausente o vacía.
	 */
	static std::optional<std::string> read_npc_id(const toml::table &table,
						      std::string_view key);

	/**
	 * @brief Determina el ID de un NPC probando varias claves.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla del NPC.
	 * @return El primer ID no vacío encontrado, o `nullopt`.
	 */
	static std::optional<std::string>
	parse_npc_id(const toml::table &table);

	/**
	 * @brief Agrega entidades genéricas y recoge las camas del mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `entities`.
	 * @param map_ids Tabla de nombres a IDs de mapa.
	 * @param map Mapa destino.
	 * @param beds Vector donde se acumulan las camas encontradas.
	 */
	static void add_entities(const toml::table &table,
				 const MapIds &map_ids, domain::world::Map &map,
				 std::vector<domain::world::MapElement> &beds);

	/**
	 * @brief Agrega los NPC declarados en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `npcs`.
	 * @param map Mapa destino.
	 */
	static void add_npcs(const toml::table &table, domain::world::Map &map);

	/**
	 * @brief Agrega los portales declarados en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `portals`.
	 * @param map_ids Tabla de nombres a IDs de mapa.
	 * @param map Mapa destino.
	 */
	static void add_portals(const toml::table &table, const MapIds &map_ids,
				domain::world::Map &map);

	/**
	 * @brief Agrega las zonas de spawn declaradas en una tabla al mapa.
	 *
	 * @pre `table` debe ser una tabla TOML válida.
	 * @param table Tabla con el arreglo `spawn_zones`.
	 * @param map Mapa destino.
	 */
	static void add_spawn_zones(const toml::table &table,
				    domain::world::Map &map);

	/**
	 * @brief Busca una celda caminable cercana a una cama.
	 *
	 * @pre `bed` debe pertenecer a `map`.
	 * @param map Mapa donde buscar.
	 * @param bed Cama cuyo spawn se quiere resolver.
	 * @return La coordenada encontrada o el spawn por defecto del mapa.
	 */
	static std::optional<math::Coordinate>
	find_bed_spawn(const domain::world::Map &map,
		       const domain::world::MapElement &bed);

	/**
	 * @brief Instancia las camas recogidas como objetos colocables.
	 *
	 * @pre `map_id` debe ser el ID de `map`.
	 * @param map Mapa destino.
	 * @param map_id ID del mapa al que pertenecen las camas.
	 * @param beds Elementos de cama ya parseados.
	 * @param next_placeable_id Contador de IDs; se incrementa por cada cama.
	 */
	static void add_beds(domain::world::Map &map, core::MapId map_id,
			     const std::vector<domain::world::MapElement> &beds,
			     core::PlaceableId &next_placeable_id);

	/**
	 * @brief Construye un mapa completo a partir de su tabla TOML.
	 *
	 * @pre `table` debe ser una tabla de mapa válida del editor.
	 * @param table Tabla TOML del mapa.
	 * @param spec Identificador, nombre, tipo y nivel del mapa.
	 * @param map_ids Tabla de nombres a IDs de mapa.
	 * @param next_placeable_id Contador compartido de IDs de objetos.
	 * @return El mapa construido.
	 */
	static std::unique_ptr<domain::world::Map>
	parse_map(const toml::table &table, const MapSpec &spec,
		  const MapIds &map_ids, core::PlaceableId &next_placeable_id);
};
} // namespace infrastructure::config

#endif // STARDEW_VALLEY_WORLD_LOADER_H
