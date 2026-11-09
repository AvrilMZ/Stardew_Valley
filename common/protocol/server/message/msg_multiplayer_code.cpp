#include "msg_multiplayer_code.h"

#include <memory>
#include <string>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message
{

MultiplayerCode::MultiplayerCode(const std::string &code)
	: MessageBase(Opcode::MULTIPLAYER_CODE)
	, code(code)
{
}

std::vector<uint8_t> MultiplayerCode::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, code);
	return buffer;
}

std::unique_ptr<MultiplayerCode> MultiplayerCode::deserialize(Socket &skt)
{
	const std::string code = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<MultiplayerCode>(code);
}

const std::string &MultiplayerCode::get_code() const
{
	return code;
}

} // namespace Protocol::Server::Message
