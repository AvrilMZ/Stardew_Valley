#include "msg_claim_set.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

ClaimSet::ClaimSet(const std::string &set_id)
	: MessageBase(Opcode::CLAIM_SET)
	, set_id(set_id)
{
}

std::vector<uint8_t> ClaimSet::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, set_id);
	return buffer;
}

std::unique_ptr<ClaimSet> ClaimSet::deserialize(Socket &skt)
{
	const std::string set_id = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<ClaimSet>(set_id);
}

const std::string &ClaimSet::get_set_id() const
{
	return set_id;
}

} // namespace Protocol::Client::Message
