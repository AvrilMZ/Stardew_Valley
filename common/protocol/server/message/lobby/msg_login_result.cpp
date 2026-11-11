#include "msg_login_result.h"

#include <cstdint>
#include <memory>
#include <vector>

#include "common/protocol/server/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::Lobby
{

LoginResult::LoginResult(LoginStatus status)
	: MessageBase(Opcode::LOGIN_RESULT)
	, status(status)
{
}

std::vector<uint8_t> LoginResult::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	buffer.push_back(static_cast<uint8_t>(status));
	return buffer;
}

std::unique_ptr<LoginResult> LoginResult::deserialize(Socket &skt)
{
	uint8_t status_byte = Protocol::Helpers::recv_uint8(skt);
	LoginStatus status = static_cast<LoginStatus>(status_byte);
	return std::make_unique<LoginResult>(status);
}

LoginStatus LoginResult::get_status() const
{
	return status;
}

} // namespace Protocol::Server::Message::Lobby
