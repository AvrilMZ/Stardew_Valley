#include "movement_handlers.h"

#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "server/application/command/start_movement_cmd.h"
#include "server/application/command/stop_movement_cmd.h"

using application::ClientRequest;
using application::command::StartMovementCommand;
using application::command::StopMovementCommand;
using application::player::PlayerManager;

namespace infrastructure::game
{
void MovementHandlers::handle_start_movement(PlayerManager &players,
					     const ClientRequest &request)
{
	const Protocol::Client::Message::Move *move =
		dynamic_cast<const Protocol::Client::Message::Move *>(
			request.msg.get());
	if (!move) {
		return;
	}

	StartMovementCommand command(players, request.player_id,
				     core::DirectionUtils::to_domain_direction(
					     move->get_direction()));
	command.execute();
}

void MovementHandlers::handle_stop_movement(PlayerManager &players,
					    const ClientRequest &request)
{
	if (dynamic_cast<const Protocol::Client::Message::StopMove *>(
		    request.msg.get()) == nullptr) {
		return;
	}

	StopMovementCommand command(players, request.player_id);
	command.execute();
}

void MovementHandlers::register_handlers(CommandHandler &handler,
					 PlayerManager &players)
{
	handler.register_handler(Protocol::Client::Message::Opcode::MOVE,
				 [&players](const ClientRequest &request) {
					 handle_start_movement(players,
							       request);
				 });

	handler.register_handler(Protocol::Client::Message::Opcode::STOP_MOVE,
				 [&players](const ClientRequest &request) {
					 handle_stop_movement(players, request);
				 });
}
} // namespace infrastructure::game
