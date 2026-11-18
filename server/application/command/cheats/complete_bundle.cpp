#include "complete_bundle.h"

namespace application::command
{
CompleteBundleCommand::CompleteBundleCommand(
	community::CommunityCenterService &community, std::string bundle_id)
	: community_(community)
	, bundle_id_(std::move(bundle_id))
{
}

void CompleteBundleCommand::execute()
{
	community_.force_complete(bundle_id_);
}
} // namespace application::command