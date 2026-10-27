#include "client.h"

#include <memory>
#include <cstdint>
#include <vector>

#include "common/constants.h"
#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "controller/commands.h"
#include "view/world_view.h"
#include "client/src/controller/net/client_protocol.h"
#include "common/protocol/server/message/msg_world_snapshot.h"

using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::SnapDTO::PlayerState;

Client::Client(const char *hostname, const char *servname)
	: socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
{
}

void Client::run()
{
	sender.start();
	receiver.start();

	WorldView world_view(config);
	ConstantRateLoop loop(FPS);
	uint64_t it = 1;
	bool exit = false;

	GameController controller(commands);

	std::vector<PlayerState> players;
	while (not exit && receiver.is_alive()) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) { // se moverá a handle_events();
			if (!controller.handle_event(event))
				exit = true;
		}

		std::shared_ptr<ServerMsg> msg;
		while (server_messages.try_pop(msg)) {
			if (msg->get_opcode() == Opcode::WORLD_SNAPSHOT) {
				WorldSnapshot &world_snapshot =
					static_cast<WorldSnapshot &>(*msg);
				players = world_snapshot.get_players();
			}
		}
		world_view.render(it, true, players);
		it = loop.sleep_until_next_frame();
	}
}

Client::~Client()
{
	if (!socket.is_stream_recv_closed())
		socket.shutdown(2); // VER CONSTANTE
	socket.close();
	commands.close();
	server_messages.close();
	sender.stop();
	sender.join();
	receiver.stop();
	receiver.join();
}
