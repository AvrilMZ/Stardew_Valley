//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_WORLD_H
#define STARDEW_VALLEY_WORLD_H
#include "map/map.h"
#include "map_position.h"
#include "server/domain/player/player.h"
#include "server/domain/world/movement/dynamic_collision.h"
#include "server/domain/world/movement/world_movement_service.h"
#include "server/domain/world/world_spawn_service.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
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
	 * @brief Elimina todos los mapas registrados en el mundo.
	 *
	 * También reinicia el orden de carga y los interiores de cabaña.
	 * Los jugadores registrados no se modifican.
	 */
	void clear_maps() noexcept;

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
	 * @brief Obtiene la cantidad máxima de jugadores del mundo.
	 *
	 * Está definida por la cantidad de cabañas de la granja.
	 *
	 * @return Cantidad de cabañas o cero si el mundo no tiene granja.
	 */
	[[nodiscard]] int max_players() const noexcept;

	/**
	 * @brief Genera un identificador de objeto colocable único en el mundo.
	 */
	[[nodiscard]] core::PlaceableId next_placeable_id() noexcept;

	/**
	 * @brief Obtiene punteros a todos los mapas registrados en el mundo.
	 *
	 * Devuelve una copia de los punteros almacenados internamente.
	 * Los punteros no transfieren la propiedad de los mapas.
	 *
	 * @return Vector de punteros modificables a los mapas registrados.
	 */
	[[nodiscard]] std::vector<Map *> all_maps();

	/**
	 * @brief Obtiene punteros constantes a todos los mapas registrados
	 * en el mundo.
	 *
	 * Devuelve una copia de los punteros almacenados internamente.
	 * Los punteros no transfieren la propiedad de los mapas.
	 *
	 * @return Vector de punteros constantes a los mapas registrados.
	 */
	[[nodiscard]] std::vector<const Map *> all_maps() const;

	/**
	 * @brief Comprueba si una posición corresponde a un tile transitable.
	 *
	 * @param position Mapa y coordenadas que se quieren comprobar.
	 * @return `true` si el mapa y el tile existen y el tile es transitable.
	 */
	[[nodiscard]] bool
	is_walkable(const MapPosition &position) const noexcept;

	/**
	 * @brief Agrega un jugador al mundo.
	 *
	 * Si ya existe un jugador conectado con ese identificador, devuelve el
	 * existente. De lo contrario, le asigna la primera cama libre de su
	 * interior (o de cualquier interior si no tiene cabaña) y lo crea en la
	 * posición de aparición disponible.
	 * Si el jugador existe dentro del listado de desconectados, se lo elimina
	 * del mismo y se lo agrega al de conectados.
	 *
	 * @param id Identificador del jugador.
	 * @param name Nombre del jugador.
	 * @return Puntero al jugador creado o existente; nullptr si no hay una
	 * posición de aparición disponible.
	 */
	[[nodiscard]] player::Player *
	add_player(core::PlayerId id,
		   const Customization::Character &character);

	/**
	 * @brief Elimina un jugador del mundo y su estado de movimiento acumulado.
	 *  
	 * Elimina al jugador asociado al id recibido del listado de jugadores
	 * conectados y lo agrega al de desconectados.
	 * 
	 * @param id Identificador del jugador.
	 */
	void remove_player(const core::PlayerId id);

	/**
	 * @brief Busca un jugador conectado por su identificador.
	 *
	 * @param id Identificador del jugador.
	 * @return Puntero al jugador encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] player::Player *find_player(core::PlayerId id) noexcept;

	/**
	 * @brief Busca un jugador desconectado por su identificador.
	 *
	 * @param id Identificador del jugador.
	 * @return Puntero al jugador encontrado o `nullptr` si no existe.
	 */
	[[nodiscard]] player::Player *
	find_disconnected_player(core::PlayerId id) noexcept;

	/**
	 * @brief Obtiene los jugadores conectados registrados en el mundo.
	 *
	 * @return Lista de punteros a los jugadores; el mundo conserva su propiedad.
	 */
	[[nodiscard]] std::vector<player::Player *> all_connected_players();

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
	 * @brief Obtiene la posición donde debe reaparecer un jugador.
	 *
	 * Usa la cama asignada. Si el jugador no tiene cama busca una posición
	 * libre en el interior de su cabaña; si no tiene cabaña, en cualquiera;
	 * si no hay cabañas, en cualquier mapa. Devuelve std::nullopt si
	 * ninguno tiene una posición.
	 *
	 * @param id Identificador del jugador.
	 */
	[[nodiscard]] std::optional<MapPosition>
	get_respawn_position(core::PlayerId id) const noexcept;

	/**
	 * @brief Establece las entidades que participan de las colisiones
	 * dinámicas (jugadores, enemigos vivos y animales).
	 *
	 * El bucle principal la llama una vez por tick con los punteros vigentes.
	 */
	void set_collision_entities(
		std::vector<const MovableEntity *> entities) noexcept;

	/**
	 * @brief Indica si otra entidad ocupa la posición exacta indicada.
	 *
	 * Los tiles portal son la excepción: no se comprueba la colisión
	 * dinámica en ellos, para que las entidades puedan superponerse.
	 */
	[[nodiscard]] bool
	is_occupied(const MovableEntity &entity,
		    const math::Coordinate &units) const noexcept;

	/**
	 * @brief Indica si una entidad puede ocupar una posición exacta.
	 *
	 * Comprueba que el área sea transitable y que no haya otra entidad en destino.
	 */
	[[nodiscard]] bool
	can_occupy(const MovableEntity &entity,
		   const math::Coordinate &units) const noexcept;

	/**
	 * @brief Actualiza el movimiento de los jugadores según el tiempo transcurrido.
	 *
	 * @param dt Duración transcurrida desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	World(const World &) = delete;
	World &operator=(const World &) = delete;

    private:
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		connected_players_;
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		disconnected_players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map> > maps_;
	std::vector<core::MapId> map_order_;
	WorldSpawnService spawn_service_;
	DynamicCollision collisions_;
	WorldMovementService movement_service_;
	core::PlaceableId next_placeable_id_{ 1 };
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
