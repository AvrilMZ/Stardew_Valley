#include "msg_cheat_complete_bundle.h"

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Cheats
{

CompleteBundle::CompleteBundle(const std::string &bundle_id)
	: MessageBase(Opcode::CHEAT_COMPLETE_BUNDLE)
	, bundle_id(bundle_id)
{
}

std::vector<uint8_t> CompleteBundle::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, bundle_id);
	return buffer;
}

std::unique_ptr<CompleteBundle> CompleteBundle::deserialize(Socket &skt)
{
	std::string bundle_id = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<CompleteBundle>(bundle_id);
}

const std::string &CompleteBundle::get_bundle_id() const
{
	return bundle_id;
}

} // namespace Protocol::Client::Message::Cheats
