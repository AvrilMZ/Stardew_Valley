//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_HANDLERS_H
#define STARDEW_VALLEY_INVENTORY_HANDLERS_H

#include "server/application/inventory/inventory_service.h"
#include "server/infrastructure/game/command_handler.h"

namespace infrastructure::game
{
class InventoryHandlers final {
    public:
	InventoryHandlers() = default;

	static void
	register_handlers(CommandHandler &handler,
			  application::inventory::InventoryService &inventory);

	InventoryHandlers(const InventoryHandlers &) = delete;
	InventoryHandlers &operator=(const InventoryHandlers &) = delete;

    private:
	static void
	handle_select_slot(application::inventory::InventoryService &inventory,
			   const application::ClientRequest &request);

	static void
	handle_move_item(application::inventory::InventoryService &inventory,
			 const application::ClientRequest &request);

	static void
	handle_use_item(application::inventory::InventoryService &inventory,
			const application::ClientRequest &request);
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_INVENTORY_HANDLERS_H
