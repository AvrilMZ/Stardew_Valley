#ifndef COMMON_CHAT_UPDATE_MSG_H
#define COMMON_CHAT_UPDATE_MSG_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/server/message/message.h"

namespace Protocol::Server::Message
{

class ChatUpdate : public MessageBase {
    private:
	const std::string sender_name;
	const std::string text;
	// const Interactable sender;
	// CAPAZ: Interactable sería algún enum o algo para indicar si es villager, player...

    public:
	ChatUpdate(const std::string &sender_name, const std::string &text);

	std::vector<uint8_t> serialize() const override;

	static std::unique_ptr<ChatUpdate> deserialize(Socket &skt);

	const std::string &get_sender_name() const;
	const std::string &get_text() const;
};

} // namespace Protocol::Server::Message

#endif // COMMON_CHAT_UPDATE_MSG_H
