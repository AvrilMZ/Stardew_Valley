#ifndef COMMON_CHAT_PUBLIC_MSG_H
#define COMMON_CHAT_PUBLIC_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/message/message.h"

namespace Protocol::Client::Message
{

class ChatPublic : public MessageBase {
    private:
	const std::string text;

    public:
	explicit ChatPublic(const std::string &text);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ChatPublic> deserialize(Socket &skt);

	const std::string &get_text() const;
};

} // namespace Protocol::Client::Message

#endif // COMMON_CHAT_PUBLIC_MSG_H
