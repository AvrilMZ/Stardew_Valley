//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_USE_ITEM_CMD_H
#define STARDEW_VALLEY_USE_ITEM_CMD_H

#include "common/math/coordinate.h"
#include "server/application/command/i_command.h"
#include "server/application/decoration/decoration_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/farming/farm_service.h"
#include "server/core/types.h"

namespace application::command
{
class UseItemCommand final : public ICommand {
    public:
	UseItemCommand(core::PlayerId id, inventory::InventoryService &inventory,
		       const math::Coordinate &target,
		       farming::FarmService *farm = nullptr,
		       decoration::DecorationService *decoration = nullptr);

	void execute() override;

	UseItemCommand(const UseItemCommand &) = delete;
	UseItemCommand &operator=(const UseItemCommand &) = delete;

    private:
	core::PlayerId id_;
	inventory::InventoryService &inventory_;
	math::Coordinate target_;
	farming::FarmService *farm_{ nullptr };
	decoration::DecorationService *decoration_{ nullptr };
};
} // namespace application::command

#endif //STARDEW_VALLEY_USE_ITEM_CMD_H
