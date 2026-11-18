//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_COMPLETE_ALL_BUNDLES_H
#define STARDEW_VALLEY_COMPLETE_ALL_BUNDLES_H

#include "i_cheat_command.h"
#include "server/application/community/community_center_service.h"

namespace application::command
{
class CompleteAllBundlesCommand final : public ICheatCommand {
    public:
	explicit CompleteAllBundlesCommand(
		community::CommunityCenterService &community);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "complete_all_bundles";
	}

	CompleteAllBundlesCommand(const CompleteAllBundlesCommand &) = delete;
	CompleteAllBundlesCommand &
	operator=(const CompleteAllBundlesCommand &) = delete;

    private:
	community::CommunityCenterService &community_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_COMPLETE_ALL_BUNDLES_H