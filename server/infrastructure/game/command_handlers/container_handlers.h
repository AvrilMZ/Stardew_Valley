//
// Handlers de las acciones del popup del cofre.
//
// Los mensajes CloseContainer y MoveContainerItem aún no están en el protocolo,
// así que el registro de opcodes queda comentado. Las funciones públicas
// reciben los campos ya decodificados y son totalmente funcionales.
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
	static void notify_open(const net::ClientsMonitor &monitor,
				core::PlayerId player_id,
				core::PlaceableId chest_id,
				const domain::inventory::Inventory &contents);

	/**
	 * @brief Avisa al cliente de que debe cerrar el popup.
	 */
	static void notify_close(const net::ClientsMonitor &monitor,
				 core::PlayerId player_id,
				 core::PlaceableId chest_id);

	/**
	 * @brief Registro de opcodes.
	 */
	void register_handlers(const CommandHandler &handler,
			  const application::chest::CommonChestService &chests,
			       const net::ClientsMonitor &monitor);

	/**
	 * @brief Cierra el popup, validando el cofre esperado.
	 */
	void handle_close(core::PlayerId player_id, core::PlaceableId chest_id,
			  application::chest::CommonChestService &chests,
			  const net::ClientsMonitor &monitor);

	/**
	 * @brief Mueve un stack entre un slot del jugador y uno del cofre.
	 */
	void handle_move(core::PlayerId player_id, std::uint8_t from_side,
			 std::uint8_t from_slot, std::uint8_t to_side,
			 std::uint8_t to_slot, std::uint8_t quantity,
			 application::chest::CommonChestService &chests,
			 const net::ClientsMonitor &monitor);
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_CONTAINER_HANDLERS_H
