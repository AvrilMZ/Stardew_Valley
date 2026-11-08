#include "msg_create_match.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

CreateMatch::CreateMatch(const std::string &name)
	: MessageBase(Opcode::CREATE_MATCH)
	, name(name)
{
}

std::vector<uint8_t> CreateMatch::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
	return buffer;
}

std::unique_ptr<CreateMatch> CreateMatch::deserialize(Socket &skt)
{
	std::string name = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<CreateMatch>(name);
}

const std::string &CreateMatch::get_name() const
{
	return name;
}

} // namespace Protocol::Client::Message::Lobby
