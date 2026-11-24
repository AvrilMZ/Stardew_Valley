//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_HANDLERS_H
#define STARDEW_VALLEY_INVENTORY_HANDLERS_H

#include "server/infrastructure/game/command_handler.h"
#include "server/application/decoration/decoration_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/mining/mining_service.h"
#include "server/application/enemy/combat_service.h"
#include "server/infrastructure/network/clients_monitor.h"

namespace infrastructure::game
{
class InventoryHandlers final {
    public:
	InventoryHandlers() = default;

	static void register_handlers(
		CommandHandler &handler, net::ClientsMonitor &monitor,
		application::inventory::InventoryService &inventory,
		application::farming::FarmService *farm = nullptr,
		const application::mining::MiningService *mining = nullptr,
		application::enemy::CombatService *combat = nullptr,
		application::decoration::DecorationService *decoration = nullptr);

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
			net::ClientsMonitor &monitor,
			application::inventory::InventoryService &inventory,
			application::farming::FarmService *farm,
			const application::mining::MiningService *mining,
			application::enemy::CombatService *combat,
			application::decoration::DecorationService *decoration);
};
} // namespace infrastructure::game

#endif //STARDEW_VALLEY_INVENTORY_HANDLERS_H
