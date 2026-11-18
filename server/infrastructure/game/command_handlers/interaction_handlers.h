#ifndef STARDEW_VALLEY_INTERACTION_HANDLERS_H
#define STARDEW_VALLEY_INTERACTION_HANDLERS_H

#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"
#include "server/domain/world/map_position.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/enemy/combat_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/market/market_service.h"
#include "server/application/mining/mining_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
/**
 * @brief Registra los mensajes relacionados con interacciones cliqueables
 * (cama, comerciantes, regalos de inventario).
 */
class InteractionHandlers final {
    public:
	static void register_handlers(
		CommandHandler &handler,
		application::day::DayService &day_service,
		domain::world::World &world,
		application::market::MarketService &market,
		net::ClientsMonitor &monitor,
		application::farming::FarmService *farm = nullptr,
		application::mining::MiningService *mining = nullptr,
		application::dungeon::DungeonChestService *chests = nullptr,
		application::enemy::CombatService *combat = nullptr,
		application::community::CommunityCenterService *community =
			nullptr);

    private:
	static void handle_interact(
		application::day::DayService &day_service,
		domain::world::World &world,
		application::market::MarketService &market,
		net::ClientsMonitor &monitor,
		const application::farming::FarmService *farm,
		const application::mining::MiningService *mining,
		application::dungeon::DungeonChestService *chests,
		application::enemy::CombatService *combat,
		const application::community::CommunityCenterService *community,
		const application::ClientRequest &request);

	/**
	 * @brief Chequea si la distancia entre el jugador y la posición del
	 * objetivo está dentro del radio de interacción válido.
	 */
	static bool is_near(const domain::world::MapPosition &player_position,
			    const domain::world::MapPosition &target_position);

	/**
	 * @brief Chequea si en la posición cliqueada por el jugador está
	 * su cama y si el jugador está en un radio de interacción válido.
	 * Pone al jugador en su cama y lo marca como listo en caso de que
	 * todas las validaciones sean verdaderas.
	 * 
	 * @return Devuelve true si el click fue realizado sobre la cama,
	 * false en caso contrario.
	 */
	static bool try_sleep(application::day::DayService &day_service,
			      domain::world::World &world,
			      const core::PlayerId player_id,
			      const domain::world::MapPosition &player_position,
			      const math::Coordinate &clicked_coordinate);

	/**
	 * @brief Chequea si en la posición cliqueada por el jugador hay un
	 * comerciante y si el jugador está en un radio de interacción válido.
	 * Establece la conexión entre el jugador y el comerciante si se
	 * cumplen las validaciones y envía un mensaje por chat informando el
	 * comienzo de la interacción
	 * 
	 * @return Devuelve true si el click fue realizado sobre un comerciante,
	 * false en caso contrario.
	 */
	static bool
	try_talk_to_merchant(const core::PlayerId player_id,
			     const domain::world::MapPosition &player_position,
			     const math::Coordinate &clicked_coordinate,
			     application::market::MarketService &market,
			     net::ClientsMonitor &monitor);

	/**
	 * @brief Detecta un clic sobre el centro comunitario y envía por chat
	 * el estado de sus sets.
	 *
	 * @return Devuelve true si el clic correspondió al centro comunitario.
	 */
	static bool try_use_community_center(
		const core::PlayerId player_id, domain::world::World &world,
		const domain::world::MapPosition &player_position,
		const math::Coordinate &clicked_coordinate,
		const application::community::CommunityCenterService &community,
		net::ClientsMonitor &monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_INTERACTION_HANDLERS_H
