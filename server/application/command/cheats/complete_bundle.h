//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_COMPLETE_BUNDLE_H
#define STARDEW_VALLEY_COMPLETE_BUNDLE_H

#include <string>
#include <string_view>

#include "i_cheat_command.h"
#include "server/application/community/community_center_service.h"

namespace application::command
{
class CompleteBundleCommand final : public ICheatCommand {
    public:
	CompleteBundleCommand(community::CommunityCenterService &community,
			      std::string bundle_id);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "complete_bundle";
	}

	CompleteBundleCommand(const CompleteBundleCommand &) = delete;
	CompleteBundleCommand &
	operator=(const CompleteBundleCommand &) = delete;

    private:
	community::CommunityCenterService &community_;
	std::string bundle_id_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_COMPLETE_BUNDLE_H