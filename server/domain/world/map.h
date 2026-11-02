//
// Created by avril on 13/10/26.
//

#ifndef STARDEW_VALLEY_MAP_H
#define STARDEW_VALLEY_MAP_H
#include "tile.h"
#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/decoration/bed.h"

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
	    int height, MapType type = MapType::Farm);

	[[nodiscard]] core::MapId get_id() const noexcept;
	[[nodiscard]] std::string_view get_name() const noexcept;
	[[nodiscard]] int get_width() const noexcept;
	[[nodiscard]] int get_height() const noexcept;
	[[nodiscard]] MapType get_type() const noexcept;
	[[nodiscard]] bool is_farm() const noexcept;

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
	 * @brief Reemplaza el tile en una coordenada válida.
	 *
	 * No hace nada si la coordenada está fuera de los límites del mapa.
	 *
	 * @param c Coordenada del tile que se reemplazará.
	 * @param t Nuevo valor del tile.
	 */
	void set_tile(math::Coordinate c, Tile t);

	/**
	 * @brief Agrega un objeto colocable al mapa.
	 *
	 * @param placeable Objeto cuya propiedad se transfiere al mapa.
	 * @return false si el objeto es nulo o ya existe un placeable con su ID.
	 */
	[[nodiscard]] bool
	add_placeable(std::unique_ptr<decoration::Placeable> placeable);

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
	 * @brief Asigna una cama del mapa a un jugador.
	 *
	 * @param player_id Identificador del jugador que recibirá la asignación.
	 * @param bed_id Identificador del objeto que se asignará como cama.
	 * @return false si el placeable no existe o no es una cama.
	 */
	[[nodiscard]] bool assign_bed(core::PlayerId player_id,
				      core::PlaceableId bed_id);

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

	/**
	 * @brief Busca una posición de aparición predeterminada transitable.
	 *
	 * Prefiere el centro del mapa; si no es transitable, busca desde la
	 * esquina superior izquierda por filas.
	 *
	 * @return La primera posición válida encontrada o std::nullopt.
	 */
	[[nodiscard]] std::optional<math::Coordinate>
	find_default_spawn() const noexcept;

	Map(const Map &) = delete;
	Map &operator=(const Map &) = delete;

    private:
	core::MapId id_;
	std::string name_;
	int width_;
	int height_;
	MapType type_;
	std::vector<Tile> tiles_;
	std::unordered_map<core::PlayerId, core::PlaceableId>
		bed_of_player_; // spawn_points
	std::unordered_map<core::PlaceableId,
			   std::unique_ptr<decoration::Placeable> >
		placeables_;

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
