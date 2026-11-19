#include "msg_characters.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

Characters::Characters(const std::vector<DTO::PlayerCharacter> &characters)
	: MessageBase(Opcode::CHARACTERS)
	, characters(characters)
{
}

std::vector<uint8_t> Characters::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(characters.size()));
	for (const auto &character : characters) {
		character.serialize(buffer);
	}
	return buffer;
}

std::unique_ptr<Characters> Characters::deserialize(Socket &skt)
{
	uint8_t characters_sz = Protocol::Helpers::recv_uint8(skt);
	std::vector<DTO::PlayerCharacter> characters;
	for (uint8_t i = 0; i < characters_sz; i++) {
		characters.push_back(DTO::PlayerCharacter::deserialize(skt));
	}
	return std::make_unique<Characters>(characters);
}

const std::vector<DTO::PlayerCharacter> &Characters::get_characters() const
{
	return characters;
}

} // namespace Protocol::Server::Message
