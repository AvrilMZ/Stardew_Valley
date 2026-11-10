#include "client.h"

#include <memory>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "view/world_view.h"
#include "client/src/net/client_protocol.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/login_status.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"

#define RDWR 2

using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::MapLayout;
using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerStats;
using Protocol::Server::Message::MultiplayerCode;
using Protocol::Client::Message::Lobby::Login;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Server::Message::Lobby::LoginStatus;
using Protocol::Server::Message::Lobby::LoginResult;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using Protocol::Server::Message::Lobby::JoinMatchStatus;

namespace
{
// TODO: reemplazar valores por los obtenidos del lobby
constexpr const char *TEST_MATCH_NAME = "Test Match";
constexpr const char *TEST_MATCH_CODE = "0";
constexpr const char *TEST_HOST_USERNAME = "host";
constexpr const char *TEST_GUEST_USERNAME = "guest";
} // namespace

Client::Client(const char *hostname, const char *servname, GameMode mode)
	: mode(mode)
	, socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
{
}

// TODO: agregar opciones de retomar y listar
void Client::enter_match()
{
	// TODO: REEMPLAZAR ESTE BLOQUE POR LA LINEA COMENTADA CUANDO
	// SE PUEDAN INGRESAR USERNAMES !!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	if (mode == GameMode::MULTIPLAYER) {
		protocol.send_message(Login(TEST_GUEST_USERNAME));
	} else {
		protocol.send_message(Login(TEST_HOST_USERNAME));
	}
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

	// Login
	// protocol.send_message(Login(username));
	std::unique_ptr<ServerMsg> login_msg = protocol.recv_message();
	if (login_msg->get_opcode() != Opcode::LOGIN_RESULT) {
		throw std::runtime_error("Unexpected server response in lobby");
	}

	const auto &login_result = static_cast<const LoginResult &>(*login_msg);
	if (login_result.get_status() != LoginStatus::OK) {
		throw std::runtime_error("Could not log in");
	}

	// Create / Join matches requests
	if (mode == GameMode::MULTIPLAYER) {
		protocol.send_message(JoinMatch(TEST_MATCH_CODE));
	} else {
		protocol.send_message(CreateMatch(TEST_MATCH_NAME));
	}

	std::unique_ptr<ServerMsg> msg = protocol.recv_message();
	if (msg->get_opcode() != Opcode::JOIN_MATCH_RESULT) {
		throw std::runtime_error("Unexpected server response in lobby");
	}

	const auto &result = static_cast<const JoinMatchResult &>(*msg);
	if (result.get_status() != JoinMatchStatus::OK) {
		throw std::runtime_error("Could not join match");
	}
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
		} else if (msg->get_opcode() == Opcode::MAP) {
			const auto &map = static_cast<const MapLayout &>(*msg);
			world_state.update_map(
				map.get_width(), map.get_height(),
				map.get_asset_paths(), map.get_tiles(),
				map.get_overlays(), map.get_elements());
		} else if (msg->get_opcode() == Opcode::WORLD_SNAPSHOT) {
			const auto &snapshot =
				static_cast<const WorldSnapshot &>(*msg);

			world_state.update_game_time(snapshot.get_game_time());
			world_state.update_tilled_tiles(
				snapshot.get_tilled_tiles());

			std::vector<uint16_t> present;
			for (const auto &p : snapshot.get_players()) {
				world_state.players().update(
					p.id, p.coordinate.x, p.coordinate.y,
					p.direction, p.is_moving);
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
		} else if (msg->get_opcode() == Opcode::MULTIPLAYER_CODE) {
			const auto &code_msg =
				static_cast<const MultiplayerCode &>(*msg);
			world_state.set_multiplayer_code(code_msg.get_code());
		}
	}
}

void Client::run()
{
	enter_match();

	sender.start();
	receiver.start();
	started = true;

	WorldView world_view(config);
	GameController controller(commands, world_state.inventory());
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
		socket.shutdown(RDWR); // TODO: VER CONSTANTE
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
