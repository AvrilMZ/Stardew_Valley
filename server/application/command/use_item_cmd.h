//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_USE_ITEM_CMD_H
#define STARDEW_VALLEY_USE_ITEM_CMD_H

#include "server/application/command/i_command.h"
#include "server/application/inventory/inventory_service.h"
#include "server/core/types.h"

namespace application::command
{
class UseItemCommand final : public ICommand {
    public:
	UseItemCommand(inventory::InventoryService &inventory,
		       core::PlayerId id);

	void execute() override;

	UseItemCommand(const UseItemCommand &) = delete;
	UseItemCommand &operator=(const UseItemCommand &) = delete;

    private:
	inventory::InventoryService &inventory_;
	core::PlayerId id_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_USE_ITEM_CMD_H
