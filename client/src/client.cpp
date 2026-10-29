#include "client.h"

#include <memory>
#include <cstdint>
#include <vector>

#include "common/constants.h"
#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "view/world_view.h"
#include "client/src/controller/net/client_protocol.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_world_snapshot.h"

using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::PlayerInventory;

static float to_tiles(int server_units)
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

// TODO: Mudar a un handler
void Client::process_server_messages()
{
	std::shared_ptr<ServerMsg> msg;
	while (server_messages.try_pop(msg)) {
		if (msg->get_opcode() ==
		    Opcode::WORLD_SNAPSHOT) { // TODO: Reemplazar después por un diccionario
			const auto &snapshot =
				static_cast<const WorldSnapshot &>(*msg);

			std::vector<uint16_t> present;
			for (const auto &p : snapshot.get_players()) {
				world_state.players().update(
					p.id, to_tiles(p.coordinate.x),
					to_tiles(p.coordinate.y), p.direction,
					p.is_moving);
				present.push_back(p.id);
			}
		} else if (msg->get_opcode() == Opcode::PLAYER_INVENTORY) {
			const auto &message =
				static_cast<const PlayerInventory &>(*msg);
			Inventory &inventory = world_state.inventory();
			const auto &slots = message.get_inventory();
			for (std::size_t i = 0;
			     i < slots.size() && i < inventory.size(); ++i)
				inventory.set_slot(i, slots[i].name,
						   slots[i].quantity);
			inventory.select(message.get_selected_slot());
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
