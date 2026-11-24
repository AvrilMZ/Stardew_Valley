#ifndef STARDEW_VALLEY_WORLD_MOVEMENT_SERVICE_H
#define STARDEW_VALLEY_WORLD_MOVEMENT_SERVICE_H

#include <chrono>
#include <memory>
#include <unordered_map>

#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map/map.h"
#include "server/domain/world/map_position.h"

namespace domain::world
{
class World;

/**
 * @brief Actualiza el movimiento efectivo de los jugadores del mundo.
 *
 * Conserva los acumuladores por jugador y resuelve colisiones y portales.
 */
class WorldMovementService final {
    public:
	WorldMovementService(double move_speed_tiles_per_second,
			     const World &world);

	/**
	 * @brief Actualiza el movimiento de todos los jugadores conectados.
	 *
	 * @pre elapsed_time no negativo.
	 * @param elapsed_time Tiempo transcurrido desde la actualización anterior.
	 * @param players Jugadores conectados cuyos movimientos se actualizan.
	 * @param maps Mapas usados para colisiones y portales.
	 */
	void
	update(std::chrono::duration<double> elapsed_time,
	       std::unordered_map<core::PlayerId,
				  std::unique_ptr<player::Player> > &players,
	       const std::unordered_map<core::MapId, std::unique_ptr<Map> >
		       &maps);

	/**
	 * @brief Reinicia el acumulador de movimiento de un jugador.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void reset(core::PlayerId player_id);

	/**
	 * @brief Elimina el acumulador asociado a un jugador desconectado.
	 *
	 * @param player_id Identificador del jugador.
	 */
	void remove(core::PlayerId player_id);

    private:
	std::unordered_map<core::PlayerId, double> accumulators_;
	double seconds_per_tile_;
	const World &world_;

	/**
	 * @brief Comprueba si el área que ocupa una entidad es transitable.
	 *
	 * @param map_id Mapa donde se realizará la comprobación.
	 * @param units Posición exacta en unidades.
	 * @param maps Colección de mapas disponibles.
	 * @return true si todos los tiles tocados por el área son transitables.
	 */
	[[nodiscard]] bool is_area_walkable(
		core::MapId map_id, const math::Coordinate &units,
		const std::unordered_map<core::MapId, std::unique_ptr<Map> >
			&maps) const noexcept;

	/**
	 * @brief Avanza un jugador un frame: acumula desplazamiento y consume
	 * pasos de 1 unidad hasta agotar el acumulador o quedar bloqueado.
	 *
	 * @param player Jugador a mover.
	 * @param accumulator Acumulador persistente por jugador.
	 * @param elapsed_seconds Delta de tiempo del frame.
	 * @param maps Mapas cargados.
	 */
	void advance_player(
		player::Player &player, double &accumulator,
		double elapsed_seconds,
		const std::unordered_map<core::MapId, std::unique_ptr<Map> >
			&maps);

	/**
	 * @brief Intenta mover al jugador 1 unidad en `offset` si el destino es caminable.
	 *
	 * @param player Jugador a mover.
	 * @param offset Desplazamiento en unidades.
	 * @param map_id Mapa actual del jugador.
	 * @param maps Mapas cargados.
	 * @return true si se movió.
	 */
	bool try_move_one_unit(
		player::Player &player, const math::Coordinate &offset,
		core::MapId map_id,
		const std::unordered_map<core::MapId, std::unique_ptr<Map> >
			&maps) const;

	/**
	 * @brief Teletransporta al jugador si su tile es un portal con destino válido.
	 *
	 * @param player Jugador a comprobar.
	 * @param maps Mapas cargados.
	 * @return true si entró a un portal.
	 */
	bool enter_portal_if_any(
		player::Player &player,
		const std::unordered_map<core::MapId, std::unique_ptr<Map> >
			&maps) const;
};
} // namespace domain::world

#endif // STARDEW_VALLEY_WORLD_MOVEMENT_SERVICE_H
