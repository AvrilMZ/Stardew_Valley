#ifndef COMMON_CHARACTERS_H
#define COMMON_CHARACTERS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/message/message.h"
#include "common/protocol/server/message/dto/player_character_dto.h"

namespace Protocol::Server::Message
{

class Characters : public MessageBase {
    private:
	const std::vector<DTO::PlayerCharacter> characters;

    public:
	explicit Characters(const std::vector<DTO::PlayerCharacter> &characters);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<Characters> deserialize(Socket &skt);

	const std::vector<DTO::PlayerCharacter> &get_characters() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_CHARACTERS_H
