//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_WORLD_H
#define STARDEW_VALLEY_WORLD_H
#include "map.h"
#include "map_position.h"
#include "server/domain/player/player.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace domain::world
{
class World {
    public:
	explicit World(double move_speed_tiles_per_second = 4.0);

	/**
	 * @brief Agrega un mapa al mundo o reemplaza el mapa con el mismo ID.
	 *
	 * @param map Mapa cuya propiedad se transfiere al mundo.
	 */
	void add_map(std::unique_ptr<Map> map);

	/**
	 * @brief Busca un mapa por su identificador.
	 *
	 * @param id Identificador del mapa.
	 * @return Puntero al mapa encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] Map *find_map(core::MapId id) noexcept;

	/**
	 * @brief Busca un mapa por su identificador sin permitir modificarlo.
	 *
	 * @param id Identificador del mapa.
	 * @return Puntero constante al mapa encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] const Map *find_map(core::MapId id) const noexcept;

	/**
	 * @brief Cuenta los mapas registrados en el mundo.
	 *
	 * @return Cantidad de mapas.
	 */
	[[nodiscard]] std::size_t map_count() const noexcept;

	/**
	 * @brief Comprueba si una posición corresponde a un tile transitable.
	 *
	 * @param position Mapa y coordenadas que se quieren comprobar.
	 * @return `true` si el mapa y el tile existen y el tile es transitable.
	 */
	[[nodiscard]] bool
	is_walkable(const MapPosition &position) const noexcept;

	/**
	 * @brief Agrega un jugador en su punto de aparición.
	 *
	 * @param id Identificador del jugador.
	 * @param name Nombre del jugador.
	 * @return Puntero al jugador existente o agregado; `nullptr` si no hay
	 * un punto de aparición disponible.
	 */
	[[nodiscard]] player::Player *add_player(core::PlayerId id,
						 std::string_view name);

	/**
	 * @brief Elimina un jugador y su estado de movimiento acumulado.
	 *
	 * @param id Identificador del jugador.
	 */
	void remove_player(core::PlayerId id);

	/**
	 * @brief Busca un jugador por su identificador.
	 *
	 * @param id Identificador del jugador.
	 * @return Puntero al jugador encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] player::Player *find_player(core::PlayerId id) noexcept;

	/**
	 * @brief Busca un jugador sin permitir modificarlo.
	 *
	 * @param id Identificador del jugador.
	 * @return Puntero constante al jugador encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] const player::Player *
	find_player(core::PlayerId id) const noexcept;

	/**
	 * @brief Obtiene los jugadores registrados en el mundo.
	 *
	 * @return Lista de punteros a los jugadores; el mundo conserva su propiedad.
	 */
	[[nodiscard]] std::vector<player::Player *> all_players();

	/**
	 * @brief Busca la cama asignada a un jugador en cualquier mapa.
	 *
	 * @param id Identificador del jugador.
	 * @return La cama, o nullptr si el jugador no tiene una.
	 */
	[[nodiscard]] decoration::Bed *find_bed(core::PlayerId id) noexcept;

	/**
	 * @brief Busca la cama asignada a un jugador sin permitir modificarla.
	 *
	 * @param id Identificador del jugador.
	 * @return Puntero constante a la cama o `nullptr` si no tiene una.
	 */
	[[nodiscard]] const decoration::Bed *
	find_bed(core::PlayerId id) const noexcept;

	/**
	 * @brief Actualiza el movimiento de los jugadores según el tiempo transcurrido.
	 *
	 * @param dt Duración transcurrida desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

    private:
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map> > maps_;
	// Avance pendiente de cada jugador, en unidades (menos de una unidad).
	std::unordered_map<core::PlayerId, double> move_accumulators_;
	double seconds_per_tile_{ 1.0 };

	/**
	 * @brief Comprueba si el jugador puede estar en una posición exacta.
	 *
	 * @param map_id Mapa en el que está.
	 * @param units Posición en unidades del mundo.
	 * @return `true` si todos los tiles que toca el jugador son transitables.
	 */
	[[nodiscard]] bool
	is_area_walkable(core::MapId map_id,
			 const math::Coordinate &units) const noexcept;

	/**
	 * @brief Busca primero el punto de aparición del jugador y luego uno por defecto.
	 *
	 * @param id Identificador del jugador.
	 * @return Posición de aparición disponible o `std::nullopt` si no hay ninguna.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_spawn_for(core::PlayerId id) const;

	/**
	 * @brief Convierte una dirección en el desplazamiento de un tile.
	 *
	 * @param direction Dirección del movimiento.
	 * @return Desplazamiento en coordenadas; cero si la dirección no coincide
	 * con una dirección conocida.
	 */
	[[nodiscard]] static math::Coordinate
	direction_offset(core::Direction direction) noexcept;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
