#include <gtest/gtest.h>

#include <memory>
#include <optional>

#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "server/application/client_request.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using Protocol::Client::Message::Move;
using Protocol::Client::Message::StopMove;

// Comprueba que los mensajes actualicen el movimiento y que detenerlo
// conserve la última dirección.
TEST(CommandHandlerMovementTest, StartsAndStopsMovement)
{
	tests::FakePlayerManager players;
	const core::PlayerId player_id{ 7 };
	auto &player = players.add(player_id, tests::make_character("Player"));
	infrastructure::game::CommandHandler handler;
	infrastructure::game::MovementHandlers::register_handlers(handler,
								  players);

	struct DirectionCase {
		common::Direction protocol_direction;
		core::Direction domain_direction;
	};

	const DirectionCase cases[] = {
		{ .protocol_direction = common::UP,
		  .domain_direction = core::Direction::North },
		{ .protocol_direction = common::DOWN,
		  .domain_direction = core::Direction::South },
		{ .protocol_direction = common::LEFT,
		  .domain_direction = core::Direction::West },
		{ .protocol_direction = common::RIGHT,
		  .domain_direction = core::Direction::East },
	};

	for (const auto &direction_case : cases) {
		const application::ClientRequest request{
			application::ClientRequest::Type::Message,
			player_id,
			std::nullopt,
			std::make_shared<Move>(
				direction_case.protocol_direction),
		};

		handler.handle(request);

		EXPECT_TRUE(player.get_movement().is_moving);
		EXPECT_EQ(player.get_movement().direction,
			  direction_case.domain_direction);
	}

	handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		player_id,
		std::nullopt,
		std::make_shared<StopMove>(),
	});

	EXPECT_FALSE(player.get_movement().is_moving);
	EXPECT_EQ(player.get_movement().direction, core::Direction::East);
}

// Comprueba que los comandos dirigidos a jugadores inexistentes se ignoren sin lanzar errores.
TEST(CommandHandlerMovementTest, IgnoresUnknownPlayers)
{
	tests::FakePlayerManager players;
	infrastructure::game::CommandHandler handler;
	infrastructure::game::MovementHandlers::register_handlers(handler,
								  players);

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		core::PlayerId{ 99 },
		std::nullopt,
		std::make_shared<Move>(common::UP),
	}));

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		core::PlayerId{ 99 },
		std::nullopt,
		std::make_shared<StopMove>(),
	}));
}
