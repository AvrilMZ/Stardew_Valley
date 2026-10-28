#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "server/application/client_request.h"
#include "server/application/ports/i_player_manager.h"
#include "server/domain/world/map_position.h"
#include "server/infrastructure/game/command_handler.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"

using Protocol::Client::Message::Move;
using Protocol::Client::Message::StopMove;

namespace
{
class FakePlayerManager final : public application::ports::IPlayerManager {
    public:
	domain::player::Player &add(const core::PlayerId id,
				    std::string name) override
	{
		auto player = std::make_unique<domain::player::Player>(
			id, name, domain::world::MapPosition{});
		auto *raw = player.get();
		players_[id] = std::move(player);
		return *raw;
	}

	void remove(const core::PlayerId id) override
	{
		players_.erase(id);
	}

	domain::player::Player *find(const core::PlayerId id) override
	{
		const auto it = players_.find(id);
		return it == players_.end() ? nullptr : it->second.get();
	}

	std::vector<domain::player::Player *> all() override
	{
		std::vector<domain::player::Player *> result;
		for (auto &entry : players_) {
			result.push_back(entry.second.get());
		}
		return result;
	}

    private:
	std::unordered_map<core::PlayerId,
			   std::unique_ptr<domain::player::Player> >
		players_;
};
} // namespace

TEST(CommandHandlerMovementTest, StartsAndStopsMovement)
{
	FakePlayerManager players;
	const core::PlayerId player_id{ 7 };
	auto &player = players.add(player_id, "Player");
	infrastructure::game::CommandHandler handler;
	infrastructure::game::MovementHandlers::register_handlers(handler,
								  players);

	struct DirectionCase {
		Direction protocol_direction;
		core::Direction domain_direction;
	};

	const DirectionCase cases[] = {
		{ UP, core::Direction::North },
		{ DOWN, core::Direction::South },
		{ LEFT, core::Direction::West },
		{ RIGHT, core::Direction::East },
	};

	for (const auto &direction_case : cases) {
		const application::ClientRequest request{
			application::ClientRequest::Type::Message,
			player_id,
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
		std::make_shared<StopMove>(),
	});

	EXPECT_FALSE(player.get_movement().is_moving);
	EXPECT_EQ(player.get_movement().direction, core::Direction::East);
}

TEST(CommandHandlerMovementTest, IgnoresUnknownPlayers)
{
	FakePlayerManager players;
	infrastructure::game::CommandHandler handler;
	infrastructure::game::MovementHandlers::register_handlers(handler,
								  players);

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		core::PlayerId{ 99 },
		std::make_shared<Move>(UP),
	}));

	EXPECT_NO_THROW(handler.handle(application::ClientRequest{
		application::ClientRequest::Type::Message,
		core::PlayerId{ 99 },
		std::make_shared<StopMove>(),
	}));
}
