#ifndef PLAYER_CHARACTER_DTO_H
#define PLAYER_CHARACTER_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/customization/character.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct PlayerCharacter {
	uint16_t id;
	Customization::Character character;

	void serialize(std::vector<uint8_t> &buffer) const
	{
		Protocol::Helpers::add_uint16_to_buffer(buffer, id);
		Protocol::Helpers::add_character_to_buffer(buffer, character);
	}

	static PlayerCharacter deserialize(Socket &skt)
	{
		uint16_t id = Protocol::Helpers::recv_uint16(skt);
		Customization::Character character =
			Protocol::Helpers::recv_character(skt);
		return PlayerCharacter{ id, character };
	}

	bool operator==(const PlayerCharacter &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // PLAYER_CHARACTER_DTO_H
