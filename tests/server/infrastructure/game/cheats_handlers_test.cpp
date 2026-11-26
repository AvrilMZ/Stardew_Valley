#include "server/infrastructure/game/command_handlers/cheats_handlers.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/protocol/client/message/cheats/msg_cheat_complete_bundle.h"
#include "common/protocol/server/message/msg_community_status_update.h"
#include "common/protocol/server/message/msg_game_completed.h"
#include "server/application/client_request.h"
#include "server/application/community/community_center_service.h"
#include "server/application/item/item_registry.h"
#include "server/core/types.h"
#include "server/domain/community/community_set.h"
#include "server/domain/config/game_config.h"
#include "tests/server/support/fake_player_manager.h"

using application::ClientRequest;
using application::community::CommunityCenterService;
using application::item::ItemRegistry;
using domain::community::CommunitySet;
using domain::community::Requirement;
using domain::community::RequirementKind;
using domain::community::Reward;
using domain::community::RewardKind;
using domain::config::GameConfig;
using infrastructure::game::CheatsHandlers;
using infrastructure::net::ClientsMonitor;
using Protocol::Client::Message::Cheats::CompleteBundle;
using Protocol::Server::Message::CommunityStatusUpdate;
using Protocol::Server::Message::GameCompleted;

using ServerMsg = ClientsMonitor::ServerMsg;
using MsgQueue = Queue<std::shared_ptr<ServerMsg> >;

namespace
{
const core::PlayerId PLAYER{ 1 };
const core::PlayerId OTHER{ 2 };

CommunitySet make_set(const std::string &id, const std::int32_t amount)
{
	Requirement requirement;
	requirement.kind = RequirementKind::DonateGold;
	requirement.amount = 10;

	Reward reward;
	reward.kind = RewardKind::Gold;
	reward.amount = amount;

	return { id, "Set", { requirement }, reward };
}
} // namespace

class CheatsHandlersTest : public ::testing::Test {
    protected:
	tests::FakePlayerManager players;
	ItemRegistry items;
	GameConfig config;
	CommunityCenterService community{ players, items,
					  std::vector<CommunitySet>{
						  make_set("crops", 500),
						  make_set("animals", 300) },
					  config };
	ClientsMonitor monitor;
	MsgQueue first_messages;
	MsgQueue second_messages;

	CheatsHandlersTest()
	{
		players.add(PLAYER, "First");
		players.add(OTHER, "Second");
		monitor.add_client_queue(PLAYER, first_messages);
		monitor.add_client_queue(OTHER, second_messages);
	}

	// Comprueba que ambas colas recibieron un estado del centro comunitario.
	void expect_status_broadcast()
	{
		for (MsgQueue *queue : { &first_messages, &second_messages }) {
			std::shared_ptr<ServerMsg> message;
			ASSERT_TRUE(queue->try_pop(message));
			ASSERT_NE(dynamic_cast<const CommunityStatusUpdate *>(
					  message.get()),
				  nullptr);
		}
	}
};

// Comprueba que el cheat de un bundle refresque el estado en todos los clientes.
TEST_F(CheatsHandlersTest, CompleteBundleBroadcastsUpdatedStatus)
{
	ClientRequest request;
	request.player_id = PLAYER;
	request.msg = std::make_shared<CompleteBundle>("crops");

	CheatsHandlers::handle_complete_bundle(request, community, monitor);

	expect_status_broadcast();

	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(first_messages.try_pop(message));
	EXPECT_FALSE(second_messages.try_pop(message));
}

// Comprueba que el cheat global refresque el estado y avise una sola vez de
// que la partida quedó completada.
TEST_F(CheatsHandlersTest, CompleteAllBundlesBroadcastsStatusAndCompletionOnce)
{
	ClientRequest request;
	request.player_id = PLAYER;

	CheatsHandlers::handle_complete_all_bundles(request, community,
						    monitor);

	expect_status_broadcast();
	for (MsgQueue *queue : { &first_messages, &second_messages }) {
		std::shared_ptr<ServerMsg> message;
		ASSERT_TRUE(queue->try_pop(message));
		EXPECT_NE(dynamic_cast<const GameCompleted *>(message.get()),
			  nullptr);
		EXPECT_FALSE(queue->try_pop(message));
	}

	// Repetir el cheat sólo refresca el estado: no reavisa la finalización.
	CheatsHandlers::handle_complete_all_bundles(request, community,
						    monitor);

	expect_status_broadcast();
	std::shared_ptr<ServerMsg> message;
	EXPECT_FALSE(first_messages.try_pop(message));
	EXPECT_FALSE(second_messages.try_pop(message));
}
