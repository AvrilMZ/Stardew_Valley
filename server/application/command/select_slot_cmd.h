//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_INVENTORY_CMD_H
#define STARDEW_VALLEY_INVENTORY_CMD_H

#include <cstddef>

#include "server/application/command/i_command.h"
#include "server/application/inventory/inventory_service.h"
#include "server/core/types.h"

namespace application::command
{
/**
 * @brief Cambia el slot seleccionado de la hotbar.
 */
class SelectSlotCommand final : public ICommand {
    public:
	SelectSlotCommand(inventory::InventoryService &inventory,
			  core::PlayerId id, std::size_t slot);

	void execute() override;

    private:
	inventory::InventoryService &inventory_;
	core::PlayerId id_;
	std::size_t slot_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_INVENTORY_CMD_H
