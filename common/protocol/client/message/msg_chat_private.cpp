#include <memory>
#include <string>
#include <vector>

#include "msg_chat_private.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

ChatPrivate::ChatPrivate(const std::string &target, const std::string &text)
	: MessageBase(Opcode::CHAT_PRIVATE)
	, target(target)
	, text(text)
{
}

std::vector<uint8_t> ChatPrivate::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, target);
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, text);
	return buffer;
}

std::unique_ptr<ChatPrivate> ChatPrivate::deserialize(Socket &skt)
{
	const std::string target = Protocol::Helpers::recv_str_with_len(skt);
	const std::string text = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<ChatPrivate>(target, text);
}

const std::string &ChatPrivate::get_target() const
{
	return target;
}

const std::string &ChatPrivate::get_text() const
{
	return text;
}

} // namespace Protocol::Client::Message
