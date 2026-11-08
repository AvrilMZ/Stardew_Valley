#include "msg_join_match.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

JoinMatch::JoinMatch(const std::string &code)
	: MessageBase(Opcode::JOIN_MATCH)
	, code(code)
{
}

std::vector<uint8_t> JoinMatch::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, code);
	return buffer;
}

std::unique_ptr<JoinMatch> JoinMatch::deserialize(Socket &skt)
{
	std::string code = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<JoinMatch>(code);
}

const std::string &JoinMatch::get_code() const
{
	return code;
}

} // namespace Protocol::Client::Message::Lobby
