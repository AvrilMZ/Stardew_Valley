//
// Handlers de las acciones del popup del cofre.
//

#ifndef STARDEW_VALLEY_CONTAINER_HANDLERS_H
#define STARDEW_VALLEY_CONTAINER_HANDLERS_H

#include <cstddef>
#include <cstdint>

#include "../../../application/decoration/common_chest_service.h"
#include "server/core/types.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/network/clients_monitor.h"
#include "server/domain/inventory/inventory.h"

namespace infrastructure::game
{
class ContainerHandlers final {
    public:
	/**
	 * @brief Arma y envía el snapshot de los slots del cofre abierto.
	 */
	static void notify_open(net::ClientsMonitor &monitor,
				core::PlayerId player_id,
				const math::Coordinate &tile,
				const domain::inventory::Inventory &contents);

	/**
	 * @brief Avisa al cliente de que debe cerrar el popup.
	 */
	static void notify_close(net::ClientsMonitor &monitor,
				 core::PlayerId player_id);

	/**
	 * @brief Registro de opcodes.
	 */
	void register_handlers(CommandHandler &handler,
			       application::chest::CommonChestService &chests,
			       net::ClientsMonitor &monitor);

	/**
	 * @brief Cierra el popup.
	 */
	void handle_close(core::PlayerId player_id,
			  application::chest::CommonChestService &chests,
			  net::ClientsMonitor &monitor);

	/**
	 * @brief Mueve un stack entre un slot del jugador y uno del cofre.
	 */
	void handle_move(core::PlayerId player_id,
			 application::chest::ChestSide from_side,
			 std::uint8_t from_slot,
			 application::chest::ChestSide to_side,
			 std::uint8_t to_slot, std::uint8_t quantity,
			 application::chest::CommonChestService &chests,
			 net::ClientsMonitor &monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_CONTAINER_HANDLERS_H
