#ifndef STARDEW_VALLEY_INTERACTION_HANDLERS_H
#define STARDEW_VALLEY_INTERACTION_HANDLERS_H

#include "common/math/coordinate.h"
#include "server/core/types.h"
#include "server/domain/world/world.h"
#include "server/domain/world/map_position.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/market/market_service.h"
#include "server/application/animal/animal_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
/**
 * @brief Registra los mensajes de interacción con el mundo:
 * cama, comerciantes, centro comunitario, cofres y cosecha.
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
		application::animal::AnimalService *animals = nullptr,
		application::dungeon::DungeonChestService *chests = nullptr,
		application::community::CommunityCenterService *community =
			nullptr,
		application::inventory::InventoryService *inventory = nullptr);

    private:
	static void handle_interact(
		application::day::DayService &day_service,
		domain::world::World &world,
		application::market::MarketService &market,
		net::ClientsMonitor &monitor,
		const application::farming::FarmService *farm,
		application::animal::AnimalService *animals,
		application::dungeon::DungeonChestService *chests,
		const application::community::CommunityCenterService *community,
		application::inventory::InventoryService *inventory,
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
			      core::PlayerId player_id,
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
	try_talk_to_merchant(core::PlayerId player_id,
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
		core::PlayerId player_id, domain::world::World &world,
		const domain::world::MapPosition &player_position,
		const math::Coordinate &clicked_coordinate,
		const application::community::CommunityCenterService &community,
		net::ClientsMonitor &monitor);

	static bool try_gift(core::PlayerId player_id,
			     domain::world::World &world,
			     application::inventory::InventoryService *inventory,
			     net::ClientsMonitor &monitor,
			     const domain::world::MapPosition &player_position,
			     const math::Coordinate &clicked_coordinate);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_INTERACTION_HANDLERS_H
