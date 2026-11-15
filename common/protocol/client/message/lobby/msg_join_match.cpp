#include "msg_join_match.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

JoinMatch::JoinMatch(const std::string &code,
		     const Customization::Character &character)
	: MessageBase(Opcode::JOIN_MATCH)
	, code(code)
	, character(character)
{
}

std::vector<uint8_t> JoinMatch::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, code);
	Protocol::Helpers::add_character_to_buffer(buffer, character);
	return buffer;
}

std::unique_ptr<JoinMatch> JoinMatch::deserialize(Socket &skt)
{
	std::string code = Protocol::Helpers::recv_str_with_len(skt);
	Customization::Character character =
		Protocol::Helpers::recv_character(skt);
	return std::make_unique<JoinMatch>(code, character);
}

const std::string &JoinMatch::get_code() const
{
	return code;
}

const Customization::Character &JoinMatch::get_character() const
{
	return character;
}

} // namespace Protocol::Client::Message::Lobby
