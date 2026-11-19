#include <memory>
#include <string>
#include <vector>

#include "msg_chat_update.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

ChatUpdate::ChatUpdate(const std::string &sender_name, const std::string &text)
	: MessageBase(Opcode::CHAT)
	, sender_name(sender_name)
	, text(text)
{
}

std::vector<uint8_t> ChatUpdate::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	// buffer.push_back(static_cast<uint8_t>(sender));
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, sender_name);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, text);
	return buffer;
}

std::unique_ptr<ChatUpdate> ChatUpdate::deserialize(Socket &skt)
{
	// Interactable sender = static_cast<Interactable>(Protocol::Helpers::recv_uint8(skt));
	const std::string sender_name =
		Protocol::Helpers::recv_str_with_len(skt);
	const std::string text = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<ChatUpdate>(sender_name, text);
	// return std::make_unique<ChatUpdate>(sender, sender_name, text);
}

const std::string &ChatUpdate::get_sender_name() const
{
	return sender_name;
}

const std::string &ChatUpdate::get_text() const
{
	return text;
}

}
