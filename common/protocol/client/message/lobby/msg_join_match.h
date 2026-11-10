#ifndef COMMON_JOIN_MATCH_MSG_H
#define COMMON_JOIN_MATCH_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class JoinMatch : public MessageBase {
    private:
	const std::string code;
	// Character character;

    public:
	explicit JoinMatch(const std::string &code);
	// TODO: cambiar constructor por esta línea cuando haya customización
	// JoinMatch(const std::string &code, const Character &character);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<JoinMatch> deserialize(Socket &skt);

	const std::string &get_code() const;
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_JOIN_MATCH_MSG_H
