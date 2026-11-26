#include "client.h"

#include <memory>
#include <cstdint>
#include <stdexcept>

#include "client/src/net/client_protocol.h"
#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "view/world_view.h"
#include "view/resources.h"
#include "view/SDL/game_window.h"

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

void Client::start_threads()
{
	sender.start();
	receiver.start();
	started = true;
}

void Client::update_state_from_server(WorldView &world_view)
{
	smessage_handler.handle();
	if (world_state.map().has_changed()) {
		world_view.set_map(world_state.map());
		world_state.map().known_change();
	}
}

void Client::game_loop(WorldView &world_view, GameController &controller)
{
	ConstantRateLoop loop(FPS);
	uint64_t it = 1;
	while (controller.process_events() && receiver.is_alive()) {
		update_state_from_server(world_view);
		world_view.update(world_state, it);
		world_view.render();
		it = loop.sleep_until_next_frame();
	}
}

void Client::prepare()
{
	start_threads();
	window = std::make_unique<GameWindow>(config);
	resources = std::make_unique<Resources>();
	resources->init(window->get_textures(), window->get_fonts());
	world_view = std::make_unique<WorldView>(*window, config);
	controller = std::make_unique<GameController>(
		commands, world_state.inventory(), *world_view,
		world_state.chat(), world_state.players(),
		world_state.dialogs());
	update_state_from_server(*world_view);
	world_view->update(world_state, 0);
	world_view->render();
}

void Client::run()
{
	if (!world_view || !controller) {
		throw std::logic_error(
			"Debe llamarse a prepare() antes que run()");
	}
	game_loop(*world_view, *controller);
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
