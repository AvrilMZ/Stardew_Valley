#include "client.h"

#include <memory>
#include <cstdint>
#include <stdexcept>
#include <functional>

#include "client/src/net/client_protocol.h"
#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "view/world_view.h"

#define RDWR 2

Client::Client(const char *hostname, const char *servname)
	: socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
	, lobby_handler(protocol)
	, smessage_handler(server_messages, world_state)
{
}

void Client::run(std::function<void()> on_ready)
{
	sender.start();
	receiver.start();
	started = true;

	WorldView world_view(config);
	GameController controller(commands, world_state.inventory(), world_view,
				  world_state.chat(), world_state.players());
	ConstantRateLoop loop(FPS);
	bool exit = false;
	uint64_t it = 1;

	if (on_ready) {
		on_ready();
	}

	while (not exit && receiver.is_alive()) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (!controller.handle_event(event))
				exit = true;
		}

		smessage_handler.handle();
		if (world_state.map().has_changed()) {
			world_view.set_map(world_state.map());
			world_state.map().known_change();
		}
		world_view.render(world_state, it);
		it = loop.sleep_until_next_frame();
	}
}

LobbyHandler &Client::get_lobby_handler()
{
	return lobby_handler;
}

Client::~Client()
{
	if (!socket.is_stream_recv_closed())
		socket.shutdown(RDWR);
	socket.close();
	commands.close();
	server_messages.close();

	if (started) {
		sender.stop();
		sender.join();
		receiver.stop();
		receiver.join();
	}
}
