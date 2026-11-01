//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_MOVE_ITEM_CMD_H
#define STARDEW_VALLEY_MOVE_ITEM_CMD_H

#include <cstddef>

#include "server/application/command/i_command.h"
#include "server/application/inventory/inventory_service.h"
#include "server/core/types.h"

namespace application::command
{
class MoveItemCommand final : public ICommand {
    public:
	MoveItemCommand(inventory::InventoryService &inventory,
			core::PlayerId id, std::size_t from, std::size_t to);

	void execute() override;

	MoveItemCommand(const MoveItemCommand &) = delete;
	MoveItemCommand &operator=(const MoveItemCommand &) = delete;

    private:
	inventory::InventoryService &inventory_;
	core::PlayerId id_;
	std::size_t from_;
	std::size_t to_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_MOVE_ITEM_CMD_H
