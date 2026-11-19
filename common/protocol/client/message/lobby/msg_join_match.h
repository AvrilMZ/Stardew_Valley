#ifndef COMMON_JOIN_MATCH_MSG_H
#define COMMON_JOIN_MATCH_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/customization/character.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class JoinMatch : public MessageBase {
    private:
	const std::string code;
	Customization::Character character;

    public:
	JoinMatch(const std::string &code,
		  const Customization::Character &character);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<JoinMatch> deserialize(Socket &skt);

	const std::string &get_code() const;

	const Customization::Character &get_character() const;
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_JOIN_MATCH_MSG_H
