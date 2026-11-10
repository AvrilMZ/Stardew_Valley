#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <functional>
#include <memory>
#include <unordered_map>

#include "common/socket.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/client/message/message.h"

class ClientProtocol {
    public:
	using ClientMsg = Protocol::Client::Message::MessageBase;
	using ServerMsg = Protocol::Server::Message::MessageBase;

    private:
	Socket &socket;
	using ServOpcode = Protocol::Server::Message::Opcode;
	using Deserializer =
		std::function<std::unique_ptr<ServerMsg>(Socket &)>;
	std::unordered_map<ServOpcode, Deserializer> deserializers;

    public:
	explicit ClientProtocol(Socket &skt);

	void send_message(const ClientMsg &msg);

	std::unique_ptr<ServerMsg> recv_message();

	ClientProtocol(const ClientProtocol &) = delete;
	ClientProtocol &operator=(const ClientProtocol &) = delete;
};

#endif // CLIENT_PROTOCOL_H
