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
#include "common/protocol/server/message/msg_snapshot.h"

using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::Snapshot;
using Protocol::Server::Message::SnapDTO::PlayerState;

static float to_tiles(uint16_t server_units)
{
	return static_cast<float>(server_units);
}

Client::Client(const char *hostname, const char *servname)
	: socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
{
}

void Client::process_server_messages()
{
	std::shared_ptr<ServerMsg> msg;
	while (server_messages.try_pop(msg)) {
		if (msg->get_opcode() != Opcode::SNAPSHOT)
			continue;

		const auto &snapshot = static_cast<const Snapshot &>(*msg);
		for (const auto &p : snapshot.get_players()) {
			// TODO: dir / moving
			world_state.players().update(p.id, to_tiles(p.x),
						     to_tiles(p.y), DOWN,
						     false);
		}
	}
}

void Client::run()
{
	sender.start();
	receiver.start();

	WorldView world_view(config);
	GameController controller(commands);
	ConstantRateLoop loop(FPS);
	bool exit = false;
	uint64_t it = 1;

	while (not exit && receiver.is_alive()) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (!controller.handle_event(event))
				exit = true;
		}

		process_server_messages(); // update_state_from_server()
		world_view.render(world_state, it);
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
