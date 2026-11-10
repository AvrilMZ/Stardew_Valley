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
#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/server/message/lobby/join_match_status.h"
#include "common/protocol/server/message/lobby/msg_join_match_result.h"

#define RDWR 2

using Protocol::Server::Message::Opcode;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Server::Message::Lobby::JoinMatchResult;
using Protocol::Server::Message::Lobby::JoinMatchStatus;

namespace
{
// TODO: reemplazar valores por los obtenidos del lobby
constexpr const char *TEST_MATCH_NAME = "Test Match";
constexpr const char *TEST_MATCH_CODE = "0";
} // namespace

Client::Client(const char *hostname, const char *servname, GameMode mode)
	: mode(mode)
	, socket(hostname, servname)
	, protocol(socket)
	, sender(protocol, commands)
	, receiver(protocol, server_messages)
	, smessage_handler(server_messages, world_state)
{
}

void Client::enter_match()
{
	// TODO: agregar opciones de retomar y listar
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

		smessage_handler.handle();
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
