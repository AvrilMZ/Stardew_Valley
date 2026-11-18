#include "complete_all_bundles.h"

namespace application::command
{
CompleteAllBundlesCommand::CompleteAllBundlesCommand(
	community::CommunityCenterService &community)
	: community_(community)
{
}

void CompleteAllBundlesCommand::execute()
{
	community_.force_complete_all();
}
} // namespace application::command