//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_HANDLERS_H
#define STARDEW_VALLEY_INVENTORY_HANDLERS_H

#include "server/application/inventory/inventory_service.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/application/farming/farm_service.h"

namespace infrastructure::game
{
class InventoryHandlers final {
    public:
	InventoryHandlers() = default;

	static void
	register_handlers(CommandHandler &handler,
			  application::inventory::InventoryService &inventory,
			  application::farming::FarmService *farm = nullptr);

	InventoryHandlers(const InventoryHandlers &) = delete;
	InventoryHandlers &operator=(const InventoryHandlers &) = delete;

    private:
	static void
	handle_select_slot(const application::ClientRequest &request,
			application::inventory::InventoryService &inventory);

	static void
	handle_move_item(const application::ClientRequest &request,
			application::inventory::InventoryService &inventory);

	static void
	handle_use_item(const application::ClientRequest &request,
			application::inventory::InventoryService &inventory,
			application::farming::FarmService *farm);

	static void
	handle_interact(const application::ClientRequest &request,
			application::farming::FarmService *farm);
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_INVENTORY_HANDLERS_H
