#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <functional>
#include <memory>
#include <unordered_map>

#include "common/socket.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/client/message/message.h"

namespace infrastructure::net
{

class ServerProtocol {
    public:
	using ClientMsg = Protocol::Client::Message::MessageBase;
	using ServerMsg = Protocol::Server::Message::MessageBase;

    private:
	Socket &socket;
	using ClientOpcode = Protocol::Client::Message::Opcode;
	using Deserializer =
		std::function<std::unique_ptr<ClientMsg>(Socket &)>;
	std::unordered_map<ClientOpcode, Deserializer> deserializers;

    public:
	explicit ServerProtocol(Socket &skt);

	void send_message(const ServerMsg &server_msg);

	std::unique_ptr<ClientMsg> recv_message();

	ServerProtocol(const ServerProtocol &) = delete;
	ServerProtocol &operator=(const ServerProtocol &) = delete;
};

} // namespace infrastructure::net

#endif // SERVER_PROTOCOL_H
