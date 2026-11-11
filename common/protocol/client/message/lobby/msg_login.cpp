#include "msg_login.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "common/protocol/client/opcode.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Client::Message::Lobby
{

Login::Login(const std::string &username)
	: MessageBase(Opcode::LOGIN)
	, username(username)
{
}

std::vector<uint8_t> Login::serialize() const
{
	std::vector<uint8_t> buffer = MessageBase::serialize();
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, username);
	return buffer;
}

std::unique_ptr<Login> Login::deserialize(Socket &skt)
{
	const std::string username = Protocol::Helpers::recv_str_with_len(skt);
	return std::make_unique<Login>(username);
}

const std::string &Login::get_username() const
{
	return username;
}

} // namespace Protocol::Client::Message::Lobby
