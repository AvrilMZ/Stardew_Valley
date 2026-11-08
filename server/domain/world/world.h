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
	 * @brief Transfiere al mundo la propiedad de un mapa.
	 *
	 * Si ya existe un mapa con el mismo identificador, lo reemplaza.
	 *
	 * @param map Mapa cuya propiedad se transfiere al mundo.
	 * @pre map no es nullptr.
	 */
	void add_map(std::unique_ptr<Map> map);

	/**
	 * @brief Busca un mapa por identificador.
	 *
	 * @param id Identificador del mapa que se busca.
	 * @return Puntero modificable al mapa o nullptr si no existe.
	 */
	[[nodiscard]] Map* find_map(core::MapId id) noexcept;

	/**
	 * @brief Busca un mapa por identificador.
	 *
	 * @param id Identificador del mapa que se busca.
	 * @return Puntero constante al mapa o nullptr si no existe.
	 */
	[[nodiscard]] const Map* find_map(core::MapId id) const noexcept;

	/**
	 * @brief Devuelve la cantidad de mapas registrados en el mundo.
	 */
	[[nodiscard]] std::size_t map_count() const noexcept;

	/**
	 * @brief Obtiene punteros a todos los mapas registrados en el mundo.
	 *
	 * Devuelve una copia de los punteros almacenados internamente.
	 * Los punteros no transfieren la propiedad de los mapas.
	 *
	 * @return Vector de punteros modificables a los mapas registrados.
	 */
	[[nodiscard]] std::vector<Map*> all_maps();

	/**
	 * @brief Obtiene punteros constantes a todos los mapas registrados
	 * en el mundo.
	 *
	 * Devuelve una copia de los punteros almacenados internamente.
	 * Los punteros no transfieren la propiedad de los mapas.
	 *
	 * @return Vector de punteros constantes a los mapas registrados.
	 */
	[[nodiscard]] std::vector<const Map*> all_maps() const;

	/**
	 * @brief Indica si la posición corresponde a un tile transitable.
	 *
	 * @param position Posición compuesta por identificador de mapa y coordenada.
	 * @return false si el mapa no existe, la coordenada está fuera de sus
	 * límites o el tile no es transitable.
	 */
	[[nodiscard]] bool is_walkable(const MapPosition& position) const noexcept;

	/**
	 * @brief Agrega un jugador al mundo.
	 *
	 * Si ya existe un jugador con ese identificador, devuelve el existente.
	 * De lo contrario, lo crea en la primera posición de aparición disponible.
	 *
	 * @param id Identificador del jugador.
	 * @param name Nombre del jugador.
	 * @return Puntero al jugador creado o existente; nullptr si no hay una
	 * posición de aparición disponible.
	 */
	[[nodiscard]] player::Player* add_player(core::PlayerId id,
						 std::string_view name);

	/**
	 * @brief Elimina al jugador y su acumulador de movimiento, si existen.
	 *
	 * @param id Identificador del jugador que se eliminará.
	 */
	void remove_player(core::PlayerId id);

	/**
	 * @brief Busca un jugador por identificador.
	 *
	 * @param id Identificador del jugador que se busca.
	 * @return Puntero modificable al jugador o nullptr si no existe.
	 */
	[[nodiscard]] player::Player* find_player(core::PlayerId id) noexcept;

	/**
	 * @brief Busca un jugador por identificador.
	 *
	 * @param id Identificador del jugador que se busca.
	 * @return Puntero constante al jugador o nullptr si no existe.
	 */
	[[nodiscard]] const player::Player*
	find_player(core::PlayerId id) const noexcept;

	/**
	 * @brief Devuelve punteros a todos los jugadores registrados.
	 *
	 * Los punteros no transfieren la propiedad de los jugadores.
	 */
	[[nodiscard]] std::vector<player::Player*> all_players();

	/**
	 * @brief Actualiza el movimiento de los jugadores durante el intervalo.
	 *
	 * El tiempo transcurrido se acumula hasta completar el tiempo necesario
	 * para avanzar cada tile. Un intervalo no positivo no produce cambios.
	 *
	 * @param dt Duración transcurrida desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	World(const World &) = delete;
	World &operator=(const World &) = delete;

private:
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player>> players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map>> maps_;
	std::unordered_map<core::PlayerId, double> move_accumulators_;
	double seconds_per_tile_{ 1.0 };

	/**
	 * @brief Busca una posición de aparición para un jugador.
	 *
	 * Primero busca una posición asociada a su cama y luego una posición
	 * predeterminada en alguno de los mapas.
	 *
	 * @param id Identificador del jugador.
	 * @return La posición encontrada o std::nullopt si ningún mapa ofrece una.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_spawn_for(core::PlayerId id) const;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
