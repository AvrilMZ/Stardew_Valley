#include "client.h"

#include <memory>
#include <cstdint>

#include "client/src/net/client_protocol.h"
#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "controller/handler/smessage_handler.h"
#include "sound/sound_resources.h"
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
	, window(config)
	, sounds(window.get_mixer())
	, smessage_handler(server_messages, world_state, sounds)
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
	if (world_state.world_map().previews_changed()) {
		world_view.set_world_map(world_state.world_map());
		world_state.world_map().known_previews_change();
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

bool Client::lost_connection() const
{
	return started && !receiver.is_alive();
}

void Client::run()
{
	start_threads();

	window.show();
	Resources resources;
	resources.init(window.get_textures(), window.get_fonts());

	SoundResources sound_resources;
	sound_resources.init(sounds);

	WorldView world_view(window, config);
	GameController controller(commands, world_state.inventory(), world_view,
				  world_state.chat(), world_state.players(),
				  world_state.dialogs(),
				  world_state.community(), world_state.menu(),
				  world_state.settings(), world_state.chest(),
				  world_state.world_map(), world_state.sleep(),
				  sounds);

	game_loop(world_view, controller);
	if (lost_connection()) {
		window.hide();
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
