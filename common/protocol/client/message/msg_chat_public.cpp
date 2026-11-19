#include <memory>
#include <string>
#include <string>
#include <vector>

#include "msg_chat_public.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message
{

ChatPublic::ChatPublic(const std::string &text)
	: MessageBase(Opcode::CHAT_PUBLIC)
	, text(text)
{
}

std::vector<uint8_t> ChatPublic::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, text);
	return buffer;
}

std::unique_ptr<ChatPublic> ChatPublic::deserialize(Socket &skt)
{
	const std::string text = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<ChatPublic>(text);
}

const std::string &ChatPublic::get_text() const
{
	return text;
}

}
