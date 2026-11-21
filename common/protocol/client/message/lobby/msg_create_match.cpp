#include "msg_create_match.h"

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

CreateMatch::CreateMatch(const std::string &name, const std::string &world,
			 const Customization::Character &character)
	: MessageBase(Opcode::CREATE_MATCH)
	, name(name)
	, world(world)
	, character(character)
{
}

std::vector<uint8_t> CreateMatch::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, name);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, world);
	Protocol::Helpers::add_character_to_buffer(buffer, character);
	return buffer;
}

std::unique_ptr<CreateMatch> CreateMatch::deserialize(Socket &skt)
{
	std::string name = Protocol::Helpers::recv_str_with_len(skt);
	std::string world = Protocol::Helpers::recv_str_with_len(skt);
	Customization::Character character =
		Protocol::Helpers::recv_character(skt);
	return std::make_unique<CreateMatch>(name, world, character);
}

const std::string &CreateMatch::get_name() const
{
	return name;
}

const std::string &CreateMatch::get_world_name() const
{
	return world;
}

const Customization::Character &CreateMatch::get_character() const
{
	return character;
}

} // namespace Protocol::Client::Message::Lobby
