#ifndef COMMON_CHAT_PRIVATE_MSG_H
#define COMMON_CHAT_PRIVATE_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class ChatPrivate : public MessageBase {
    private:
	const std::string target;
	const std::string text;

    public:
	ChatPrivate(const std::string &target, const std::string &text);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ChatPrivate> deserialize(Socket &skt);

	const std::string &get_target() const;

	const std::string &get_text() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_CHAT_PRIVATE_MSG_H
