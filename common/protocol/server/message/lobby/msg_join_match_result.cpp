#include "msg_join_match_result.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::Lobby
{

JoinMatchResult::JoinMatchResult(JoinMatchStatus status)
	: MessageBase(Opcode::JOIN_MATCH_RESULT)
	, status(status)
{
}

std::vector<uint8_t> JoinMatchResult::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(status));
	return buffer;
}

std::unique_ptr<JoinMatchResult> JoinMatchResult::deserialize(Socket &skt)
{
	uint8_t status_byte = Protocol::Helpers::recv_uint8(skt);
	JoinMatchStatus status = static_cast<JoinMatchStatus>(status_byte);
	return std::make_unique<JoinMatchResult>(status);
}

JoinMatchStatus JoinMatchResult::get_status() const
{
	return status;
}

} // namespace Protocol::Server::Message::Lobby
