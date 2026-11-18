//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_CARE_ALL_CROPS_H
#define STARDEW_VALLEY_CARE_ALL_CROPS_H

#include "i_cheat_command.h"
#include "server/domain/world/world.h"

namespace application::command
{
class CareAllCropsCommand final : public ICheatCommand {
    public:
	explicit CareAllCropsCommand(domain::world::World &world);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "care_all_crops";
	}

	CareAllCropsCommand(const CareAllCropsCommand &) = delete;
	CareAllCropsCommand &operator=(const CareAllCropsCommand &) = delete;

    private:
	domain::world::World &world_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_CARE_ALL_CROPS_H