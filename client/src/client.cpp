#include "client.h"

#include <memory>
#include <cstdint>
#include <stdexcept>

#include "common/config.h"
#include "common/constant_rate_loop.h"
#include "common/protocol/server/opcode.h"
#include "controller/game_controller.h"
#include "view/world_view.h"
#include "client/src/net/client_protocol.h"
#include "common/customization/character.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"
#include "common/protocol/server/message/lobby/login_status.h"
#include "common/protocol/server/message/lobby/msg_login_result.h"
// TODO: Borrar cuando se reciba apariencia del lobby
#include "common/customization/hair.h"
#include "common/customization/shirt.h"
#include "common/customization/pants.h"
#include "common/customization/hat.h"
#include "common/customization/accessory.h"

#define RDWR 2

using Protocol::Server::Message::Opcode;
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
constexpr Customization::Appearance TEST_APPEARANCE{
	Customization::Hair::HAIR_1,   Customization::Shirt::SHIRT_1,
	Customization::Pants::PANTS_1, Customization::Accessory::NONE,
	Customization::Hat::NONE,      { 80, 45, 25 },
};
} // namespace

Client::Client(const char *hostname, const char *servname, LobbyAction action,
	       const std::string &username)
	: username(username)
	, action(action)
	, socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
	, smessage_handler(server_messages, world_state)
{
}

// TODO: agregar opciones de retomar y listar
void Client::enter_match()
{
	// Login
	protocol.send_message(Login(username));
	std::unique_ptr<ServerMsg> login_msg = protocol.recv_message();
	if (login_msg->get_opcode() != Opcode::LOGIN_RESULT) {
		throw std::runtime_error("Unexpected server response in lobby");
	}

	const auto &login_result = static_cast<const LoginResult &>(*login_msg);
	if (login_result.get_status() != LoginStatus::OK) {
		throw std::runtime_error("Could not log in");
	}

	const Customization::Character character{ username, TEST_APPEARANCE };
	// Create / Join matches requests
	if (action == LobbyAction::CREATE_MATCH) {
		protocol.send_message(CreateMatch(TEST_MATCH_NAME, character));
	} else {
		protocol.send_message(JoinMatch(TEST_MATCH_CODE, character));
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

void Client::run()
{
	enter_match();

	sender.start();
	receiver.start();
	started = true;

	WorldView world_view(config);
	GameController controller(commands, world_state.inventory(), world_view,
				  world_state.chat());
	ConstantRateLoop loop(FPS);
	bool exit = false;
	uint64_t it = 1;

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
