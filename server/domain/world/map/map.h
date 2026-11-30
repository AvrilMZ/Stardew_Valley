#ifndef STARDEW_VALLEY_MAP_H
#define STARDEW_VALLEY_MAP_H

#include "map_element.h"
#include "spawn_zone.h"
#include "tile.h"
#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/decoration/placeable_registry.h"
#include "server/domain/decoration/bed.h"
#include "server/domain/farming/crop.h"
#include "server/domain/mining/mineral_node.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace domain::world
{
enum class MapType : std::uint8_t { Farm, HomeInterior, Town, Cavern };

class Map {
    public:
	Map(const core::MapId &id, const std::string &name, int width,
	    int height, MapType type = MapType::Farm, int cavern_level = 0);

	[[nodiscard]] core::MapId get_id() const noexcept;
	[[nodiscard]] std::string_view get_name() const noexcept;
	[[nodiscard]] int get_width() const noexcept;
	[[nodiscard]] int get_height() const noexcept;
	[[nodiscard]] MapType get_type() const noexcept;
	[[nodiscard]] bool is_farm() const noexcept;

	/**
	 * @brief Obtiene el número de sala de la caverna.
	 *
	 * @return Nivel comenzando en 1 para los mapas de caverna; 0 para el
	 * resto de mapas.
	 */
	[[nodiscard]] int get_cavern_level() const noexcept;

	/**
	 * @brief Indica si una coordenada pertenece a los límites del mapa.
	 *
	 * @param c Coordenada que se desea comprobar.
	 */
	[[nodiscard]] bool in_bounds(math::Coordinate c) const noexcept;

	/**
	 * @brief Busca el tile en una coordenada.
	 *
	 * @param c Coordenada del tile buscado.
	 * @return Puntero al tile o nullptr si la coordenada está fuera del mapa.
	 */
	[[nodiscard]] const Tile *tile_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si existe un tile transitable en la coordenada.
	 *
	 * @param c Coordenada que se desea comprobar.
	 * @return false si la coordenada está fuera del mapa o el tile no es
	 * transitable.
	 */
	[[nodiscard]] bool is_walkable(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si el área ocupada por una entidad es transitable.
	 *
	 * Una entidad ocupa un tile, pero mientras se desplaza entre dos tiles
	 * su área puede tocar hasta cuatro. Se comprueban todos los tiles
	 * tocados por la posición exacta en unidades.
	 *
	 * @param units Posición exacta en unidades del mundo.
	 * @return false si algún tile del área está fuera del mapa o no es
	 * transitable.
	 */
	[[nodiscard]] bool
	is_area_walkable(math::Coordinate units) const noexcept;

	/**
	 * @brief Indica si el tile puede labrarse.
	 *
	 * Sólo los mapas de tipo granja permiten labrar.
	 *
	 * @param c Coordenada del tile que se desea comprobar.
	 */
	[[nodiscard]] bool can_till(math::Coordinate c) const noexcept;

	/**
	 * @brief Labra el tile.
	 *
	 * @param c Coordenada del tile que se desea labrar.
	 * @return false si el mapa no es una granja, el tile no existe, no es
	 * labrable o ya fue labrado.
	 */
	[[nodiscard]] bool till(math::Coordinate c) noexcept;

	/**
	 * @brief Indica si existe un tile labrado en la coordenada.
	 *
	 * @param c Coordenada que se desea comprobar.
	 * @return false si la coordenada está fuera del mapa.
	 */
	[[nodiscard]] bool is_tilled(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si el tile puede cultivarse.
	 *
	 * @param c Coordenada del tile que se desea comprobar.
	 */
	[[nodiscard]] bool can_plant(math::Coordinate c) const noexcept;

	/**
	 * @brief Planta un cultivo en un tile que permite la plantación.
	 *
	 * El cultivo se mueve al tile si este está dentro del mapa, fue labrado,
	 * permite plantar y no contiene otro cultivo.
	 *
	 * @param c Coordenada del tile donde se desea plantar.
	 * @param crop Cultivo que se transferirá al mapa.
	 * @return true si el cultivo fue plantado; false si el tile no cumple
	 * las condiciones necesarias.
	 */
	[[nodiscard]] bool plant(math::Coordinate c, farming::Crop crop);

	/**
	 * @brief Obtiene el cultivo ubicado en un tile.
	 *
	 * @param c Coordenada del tile.
	 * @return Puntero modificable al cultivo o nullptr si la coordenada
	 * está fuera del mapa o el tile no contiene un cultivo.
	 */
	[[nodiscard]] farming::Crop *crop_at(math::Coordinate c) noexcept;

	/**
	 * @brief Obtiene el cultivo ubicado en un tile.
	 *
	 * @param c Coordenada del tile.
	 * @return Puntero constante al cultivo o nullptr si la coordenada
	 * está fuera del mapa o el tile no contiene un cultivo.
	 */
	[[nodiscard]] const farming::Crop *
	crop_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Riega el cultivo ubicado en un tile.
	 *
	 * Delega el riego al cultivo, que determina si puede recibir agua.
	 *
	 * @param c Coordenada del tile.
	 * @return true si el riego se realizó correctamente; false si no hay
	 * un cultivo o este no puede recibir más agua.
	 */
	[[nodiscard]] bool water(math::Coordinate c) noexcept;

	/**
	 * @brief Cosecha el cultivo ubicado en un tile.
	 *
	 * Si la cosecha se realiza correctamente y el cultivo no puede
	 * rebrotar, lo retira del tile. En caso contrario, conserva el cultivo
	 * para permitir su rebrote.
	 *
	 * @param c Coordenada del tile.
	 * @param luck Suerte entre 0 y 1 utilizada para calcular la calidad.
	 * @return Resultado de la cosecha o std::nullopt si no hay un cultivo
	 * disponible para cosechar.
	 */
	[[nodiscard]] std::optional<farming::HarvestResult>
	harvest(math::Coordinate c, double luck) noexcept;

	/**
	 * @brief Avanza un día el ciclo de vida de todos los cultivos del mapa.
	 *
	 * Delega el avance diario a cada cultivo existente.
	 */
	void advance_crops() noexcept;

	/**
	 * @brief Obtiene las coordenadas de los tiles que contienen cultivos.
	 *
	 * @return Vector con las coordenadas de los tiles que tienen un cultivo.
	 */
	[[nodiscard]] std::vector<math::Coordinate> crop_positions() const;

	/**
	 * @brief Obtiene las coordenadas de los tiles labrados (con o sin cultivos).
	 *
	 * @return Vector con las coordenadas de los tiles labrados.
	 */
	[[nodiscard]] std::vector<math::Coordinate> tilled_positions() const;

	/**
	 * @brief Busca la piedra con mineral de una coordenada.
	 *
	 * @param c Coordenada del tile.
	 * @return Puntero al mineral o nullptr si no existe.
	 */
	[[nodiscard]] const mining::MineralNode *
	mineral_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si una coordenada puede recibir una piedra con mineral.
	 *
	 * Requiere un tile transitable, sin cultivo, sin mineral y sin
	 * elementos colisionables o portales.
	 */
	[[nodiscard]] bool can_place_mineral(math::Coordinate c) const noexcept;

	/**
	 * @brief Coloca una piedra con mineral en una coordenada válida.
	 *
	 * @return false si la coordenada no puede recibir minerales.
	 */
	[[nodiscard]] bool place_mineral(math::Coordinate c,
					 mining::MineralNode node) noexcept;

	/**
	 * @brief Aplica un golpe de pico sobre la piedra de una coordenada.
	 *
	 * Si la dureza llega a cero, la piedra se retira del mapa.
	 *
	 * @return false si no hay una piedra en la coordenada.
	 */
	[[nodiscard]] bool hit_mineral(math::Coordinate c,
				       std::int32_t damage = 1) noexcept;

	/**
	 * @brief Obtiene las coordenadas de todos los minerales del mapa.
	 */
	[[nodiscard]] std::vector<math::Coordinate> mineral_positions() const;

	/**
	 * @brief Elimina todos los minerales del mapa.
	 */
	void clear_minerals() noexcept;

	/**
	 * @brief Registra una zona de spawn declarada por el editor.
	 *
	 * @return false si la zona está fuera de los límites del mapa.
	 */
	[[nodiscard]] bool add_spawn_zone(const SpawnZone &zone) noexcept;

	/**
	 * @brief Obtiene las zonas de spawn del mapa.
	 */
	[[nodiscard]] const std::vector<SpawnZone> &
	get_spawn_zones() const noexcept;

	/**
	 * @brief Reemplaza el tile en una coordenada válida.
	 *
	 * No hace nada si la coordenada está fuera de los límites del mapa.
	 *
	 * @param c Coordenada del tile que se reemplazará.
	 * @param t Nuevo valor del tile.
	 */
	void set_tile(math::Coordinate c, Tile t);

	/**
	 * @brief Guarda la capa superior visual de una coordenada.
	 */
	void set_overlay(math::Coordinate c, Tile t);

	/**
	 * @brief Indica si una coordenada tiene capa superior.
	 */
	[[nodiscard]] bool has_overlay(math::Coordinate c) const noexcept;

	/**
	 * @brief Obtiene la capa superior de una coordenada.
	 *
	 * @return Puntero al overlay o nullptr si no existe o está fuera del mapa.
	 */
	[[nodiscard]] const Tile *
	get_overlay_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Registra una entidad lógica del mapa.
	 *
	 * Las entidades no bloquean celdas por sí mismas: la ocupación física
	 * llega en las celdas exportadas por el editor.
	 */
	void add_element(MapElement element);

	/**
	 * @brief Obtiene todos los elementos del mapa.
	 */
	[[nodiscard]] const std::vector<MapElement> &
	get_elements() const noexcept;

	/**
	 * @brief Registra una celda física del editor.
	 *
	 * Combina sus propiedades lógicas con las del tile que ocupa la celda.
	 * Si la celda no es transitable, además incrementa la ocupación de su
	 * coordenada.
	 */
	void add_cell(const MapCell &cell);

	/**
	 * @brief Deshace la ocupación física añadida por una decoración.
	 *
	 * @param cell Celda que se había registrado con `add_cell`.
	 */
	void remove_cell(const MapCell &cell) noexcept;

	/**
	 * @brief Indica si una coordenada está ocupada por una celda física.
	 */
	[[nodiscard]] bool is_blocked(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si el mapa contiene un tipo de elemento.
	 */
	[[nodiscard]] bool has_element_type(MapElementType type) const noexcept;

	/**
	 * @brief Distancia desde el área de la cama hasta una coordenada.
	 *
	 * @param bed_position Posición de la cama.
	 * @param target Coordenada destino.
	 * @return Distancia calculada.
	 */
	[[nodiscard]] float
	bed_area_distance(math::Coordinate bed_position,
			  math::Coordinate target) const noexcept;

	/**
	 * @brief Obtiene el destino del portal que ocupa una coordenada.
	 *
	 * @return El mapa y la coordenada destino, o `std::nullopt` si no hay
	 * un portal en esa posición.
	 */
	[[nodiscard]] std::optional<MapPosition>
	portal_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Agrega un objeto colocable al mapa.
	 *
	 * @param placeable Objeto cuya propiedad se transfiere al mapa.
	 * @return false si el objeto es nulo o ya existe un placeable con su ID.
	 */
	[[nodiscard]] bool
	add_placeable(std::unique_ptr<decoration::Placeable> placeable);

	/**
	 * @brief Indica si una coordenada puede recibir una decoración.
	 *
	 * Requiere una coordenada dentro del mapa, un tile transitable, sin
	 * cultivo, mineral, portal, celda bloqueada, elemento del editor ni
	 * otro objeto colocable en la misma posición.
	 */
	[[nodiscard]] bool
	can_place_placeable(math::Coordinate c) const noexcept;

	/**
	 * @brief Busca un objeto colocable por su posición.
	 *
	 * @return Puntero constante al objeto o nullptr si no hay ninguno.
	 */
	[[nodiscard]] const decoration::Placeable *
	placeable_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Indica si hay un elemento lógico del editor en la coordenada.
	 */
	[[nodiscard]] bool has_element_at(math::Coordinate c) const noexcept;

	/**
	 * @brief Obtiene la versión del layout del mapa.
	 *
	 * Cambia cuando se agregan o eliminan objetos colocables, para que el
	 * bucle pueda reenviar el layout a los clientes.
	 */
	[[nodiscard]] std::uint64_t get_layout_revision() const noexcept;

	/**
	 * @brief Busca un objeto colocable por identificador.
	 *
	 * @param id Identificador del objeto que se busca.
	 * @return Puntero modificable al objeto o nullptr si no existe.
	 */
	[[nodiscard]] decoration::Placeable *
	find_placeable(core::PlaceableId id) noexcept;

	/**
	 * @brief Busca un objeto colocable por identificador.
	 *
	 * @param id Identificador del objeto que se busca.
	 * @return Puntero constante al objeto o nullptr si no existe.
	 */
	[[nodiscard]] const decoration::Placeable *
	find_placeable(core::PlaceableId id) const noexcept;

	/**
	 * @brief Devuelve la cantidad de objetos colocables del mapa.
	 */
	[[nodiscard]] std::size_t placeable_count() const noexcept;

	/**
	 * @brief Devuelve la cantidad de camas del mapa.
	 */
	[[nodiscard]] std::size_t bed_count() const noexcept;

	/**
	 * @brief Obtiene todos los objetos colocables del mapa.
	 *
	 * El mapa conserva la propiedad de los punteros.
	 */
	[[nodiscard]] std::vector<const decoration::Placeable *>
	get_all_placeables() const;

	/**
	 * @brief Elimina un objeto colocable y sus asignaciones.
	 *
	 * @return false si no existe un placeable con ese identificador.
	 */
	[[nodiscard]] bool remove_placeable(core::PlaceableId id) noexcept;

	/**
	 * @brief Asigna una cama del mapa a un jugador.
	 *
	 * @param player_id Identificador del jugador que recibirá la asignación.
	 * @param bed_id Identificador del objeto que se asignará como cama.
	 * @return false si el placeable no existe o no es una cama.
	 */
	[[nodiscard]] bool assign_bed(core::PlayerId player_id,
				      core::PlaceableId bed_id);

	/**
	 * @brief Asigna al jugador la primera cama libre del mapa.
	 *
	 * Si el jugador ya tenía una cama asignada en este mapa no hace nada y
	 * devuelve true.
	 *
	 * @return false si no hay camas libres.
	 */
	[[nodiscard]] bool assign_available_bed(core::PlayerId player_id);

	/**
	 * @brief Busca la cama asignada a un jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Puntero modificable a la cama o nullptr si no hay una cama
	 * asignada o el objeto ya no existe.
	 */
	[[nodiscard]] decoration::Bed *
	find_bed(core::PlayerId player_id) noexcept;

	/**
	 * @brief Busca la cama asignada a un jugador.
	 *
	 * @param player_id Identificador del jugador.
	 * @return Puntero constante a la cama o nullptr si no hay una cama
	 * asignada o el objeto ya no existe.
	 */
	[[nodiscard]] const decoration::Bed *
	find_bed(core::PlayerId player_id) const noexcept;

	/**
	 * @brief Obtiene la posición de aparición asociada a un jugador.
	 *
	 * @param id Identificador del jugador.
	 * @return La posición de la cama asignada o std::nullopt si no hay cama.
	 */
	std::optional<math::Coordinate>
	get_spawn_position(core::PlayerId id) const noexcept;

	Map(const Map &) = delete;
	Map &operator=(const Map &) = delete;

    private:
	core::MapId id_;
	std::string name_;
	int width_;
	int height_;
	MapType type_;
	int cavern_level_;
	std::vector<Tile> tiles_;
	std::unordered_map<std::size_t, farming::Crop> crops_;
	std::unordered_map<std::size_t, mining::MineralNode> minerals_;
	std::unordered_map<std::size_t, Tile> overlays_;
	std::vector<MapElement>
		elements_; // Todos los elementos del mapa para luego pasarle al cliente
	std::vector<std::uint16_t> blocked_cells_;
	std::vector<SpawnZone> spawn_zones_;
	PlaceableRegistry placeables_;
	std::uint64_t layout_revision_{ 0 };

	/**
	 * @brief Convierte un índice lineal en coordenada.
	 */
	[[nodiscard]] math::Coordinate
	coordinate_at(std::size_t index) const noexcept;

	/**
	 * @brief Convierte una coordenada válida en su índice lineal del arreglo.
	 *
	 * @param c Coordenada válida que se convertirá.
	 * @pre c está dentro de los límites del mapa.
	 */
	[[nodiscard]] std::size_t index(math::Coordinate c) const noexcept;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_MAP_H
