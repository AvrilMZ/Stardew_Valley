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
	 * @brief Actualiza el movimiento de los jugadores según el tiempo transcurrido.
	 *
	 * @param dt Duración transcurrida desde la actualización anterior.
	 */
	void update(std::chrono::duration<double> dt);

	World(const World &) = delete;
	World &operator=(const World &) = delete;

    private:
	// Identifica una cabaña por el mapa donde está y su posición ordinal
	// entre las cabañas de ese mapa.
	struct CabinId {
		core::MapId map_id;
		std::size_t ordinal;

		friend bool operator==(const CabinId &,
				       const CabinId &) = default;
	};

	// Representa una cabaña del mundo y vincula su ubicación con el mapa
	// interior que le corresponde, si está disponible.
	struct Cabin {
		CabinId id;
		MapPosition location;
		std::optional<core::MapId> interior_map_id;
	};

	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		connected_players_;
	std::unordered_map<core::PlayerId, std::unique_ptr<player::Player> >
		disconnected_players_;
	std::unordered_map<core::MapId, std::unique_ptr<Map> > maps_;
	std::vector<core::MapId> map_order_;
	std::vector<Cabin> cabins_;
	std::unordered_map<core::PlayerId, CabinId> cabin_by_player_;
	std::vector<core::MapId>
		home_map_ids_; // Para asociar cada cabaña con su interior
	std::unordered_map<core::PlayerId, double> move_accumulators_;
	double seconds_per_tile_{ 1.0 };
	core::PlaceableId next_placeable_id_{ 1 };

	/**
	 * @brief Asigna una cama libre en el interior asociado a la cabaña.
	 *
	 * Si el jugador no tiene cabaña asignada, busca una cama en cualquier mapa.
	 */
	void assign_available_bed(core::PlayerId id) noexcept;

	/**
	 * @brief Asigna al jugador la primera cabaña libre disponible.
	 */
	void assign_available_cabin(core::PlayerId id) noexcept;

	/**
	 * @brief Actualiza las cabañas y sus interiores según los mapas cargados.
	 */
	void refresh_cabins();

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
	 * @brief Busca una posición de aparición para un jugador.
	 *
	 * Primero busca una posición asociada a su cama, luego una posición
	 * en el interior de su cabaña, después en cualquier interior y,
	 * por último, en cualquier mapa.
	 *
	 * @param id Identificador del jugador.
	 * @return La posición encontrada o std::nullopt si ningún mapa ofrece una.
	 */
	[[nodiscard]] std::optional<MapPosition>
	find_spawn_for(core::PlayerId id) const noexcept;
};
} // namespace domain::world

#endif //STARDEW_VALLEY_WORLD_H
