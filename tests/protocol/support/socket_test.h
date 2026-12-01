#ifndef STARDEW_VALLEY_SOCKET_TEST_H
#define STARDEW_VALLEY_SOCKET_TEST_H

#include <gtest/gtest.h>

#include "common/socket.h"
#include "client/src/net/client_protocol.h"
#include "server/infrastructure/network/server_protocol.h"

namespace tests
{

/**
 * @brief Conexión real por localhost entre un ClientProtocol y un
 * ServerProtocol, para mandar un mensaje de un lado y recibirlo del otro.
 */
class SocketTest : public ::testing::Test {
    protected:
	Socket acceptor;
	Socket client;
	Socket server;
	ClientProtocol client_protocol;
	infrastructure::net::ServerProtocol server_protocol;

	SocketTest()
		: acceptor("5000")
		, client("localhost", "5000")
		, server(acceptor.accept())
		, client_protocol(client)
		, server_protocol(server)
	{
	}
};

} // namespace tests

#endif // STARDEW_VALLEY_SOCKET_TEST_H
