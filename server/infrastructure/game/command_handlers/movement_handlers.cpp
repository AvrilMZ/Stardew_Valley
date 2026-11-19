//
// Created by avril on 23/10/26.
//

#include "movement_handlers.h"

#include "common/direction.h"
#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "server/application/command/start_movement_cmd.h"
#include "server/application/command/stop_movement_cmd.h"

namespace infrastructure::game
{
core::Direction MovementHandlers::to_domain_direction(const Direction direction)
{
	switch (direction) {
	case UP:
		return core::Direction::North;
	case DOWN:
		return core::Direction::South;
	case LEFT:
		return core::Direction::West;
	case RIGHT:
		return core::Direction::East;
	}
	return core::Direction::South;
}

void MovementHandlers::handle_start_movement(application::player::PlayerManager &players,
			   const application::ClientRequest &request)
{
	const Protocol::Client::Message::Move *move =
		dynamic_cast<const Protocol::Client::Message::Move *>(
			request.msg.get());
	if (!move) {
		return;
	}

	application::command::StartMovementCommand command(
		players, request.player_id,
		to_domain_direction(move->get_direction()));
	command.execute();
}

void MovementHandlers::handle_stop_movement(application::player::PlayerManager &players,
			  const application::ClientRequest &request)
{
	if (dynamic_cast<const Protocol::Client::Message::StopMove *>(
		    request.msg.get()) == nullptr)
	{
		return;
	}

	application::command::StopMovementCommand command(players,
							  request.player_id);
	command.execute();
}

void MovementHandlers::register_handlers(
	CommandHandler &handler, application::player::PlayerManager &players)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::MOVE,
		[&players](const application::ClientRequest &request) {
			handle_start_movement(players, request);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::STOP_MOVE,
		[&players](const application::ClientRequest &request) {
			handle_stop_movement(players, request);
		});
}
} // namespace infrastructure::game
