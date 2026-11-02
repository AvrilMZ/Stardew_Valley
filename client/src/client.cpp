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
#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"

using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerStats;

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
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;

	std::shared_ptr<ServerMsg> msg;
	while (server_messages.try_pop(msg)) {
		// TODO: Reemplazar después por un diccionario
		if (msg->get_opcode() == Opcode::WELCOME) {
			const auto &welcome =
				static_cast<const Welcome &>(*msg);
			world_state.players().set_local(
				welcome.get_player_id());
		} else if (msg->get_opcode() == Opcode::WORLD_SNAPSHOT) {
			const auto &snapshot =
				static_cast<const WorldSnapshot &>(*msg);

			world_state.update_game_time(snapshot.get_game_time());

			std::vector<uint16_t> present;
			for (const auto &p : snapshot.get_players()) {
				world_state.players().update(
					p.id, to_tiles(p.coordinate.x),
					to_tiles(p.coordinate.y), p.direction,
					p.is_moving);
				present.push_back(p.id);
			}
		} else if (msg->get_opcode() == Opcode::PLAYER_INVENTORY) {
			const auto &inv_msg =
				static_cast<const PlayerInventory &>(*msg);
			world_state.inventory().select(
				inv_msg.get_selected_slot());
			const std::vector<ItemSlot> inventory =
				inv_msg.get_inventory();
			for (size_t i = 0; i < inventory.size(); i++) {
				ItemSlot slot = inventory[i];
				world_state.inventory().set_slot(i, slot.name,
								 slot.quantity);
			}
		} else if (msg->get_opcode() == Opcode::PLAYER_STATS) {
			const auto &stats_msg =
				static_cast<const PlayerStats &>(*msg);
			world_state.update_stats(stats_msg.get_stats());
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
