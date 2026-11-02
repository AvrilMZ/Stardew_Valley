//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_SELECT_SLOT_CMD_H
#define STARDEW_VALLEY_SELECT_SLOT_CMD_H

#include <cstddef>

#include "server/application/command/i_command.h"
#include "server/application/inventory/inventory_service.h"
#include "server/core/types.h"

namespace application::command
{
class SelectSlotCommand final : public ICommand {
    public:
	SelectSlotCommand(core::PlayerId id, inventory::InventoryService &inventory,
			  std::size_t slot);

	void execute() override;

	SelectSlotCommand(const SelectSlotCommand &) = delete;
	SelectSlotCommand &operator=(const SelectSlotCommand &) = delete;

    private:
	core::PlayerId id_;
	inventory::InventoryService &inventory_;
	std::size_t slot_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_SELECT_SLOT_CMD_H
