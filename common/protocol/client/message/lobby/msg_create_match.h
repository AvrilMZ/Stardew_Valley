#ifndef COMMON_CREATE_MATCH_MSG_H
#define COMMON_CREATE_MATCH_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message::Lobby
{

class CreateMatch : public MessageBase {
    private:
	const std::string name;
	// Character character;
	// elección de mundo

    public:
	explicit CreateMatch(const std::string &name);
	// TODO: cambiar constructor por esta línea cuando haya customización
	// CreateMatch(const std::string &name, const Character &character);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<CreateMatch> deserialize(Socket &skt);

	const std::string &get_name() const;
};

} // namespace Protocol::Client::Message::Lobby

#endif // COMMON_CREATE_MATCH_MSG_H
