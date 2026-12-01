#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/quality.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/cheats/msg_cheat.h"
#include "common/protocol/client/message/cheats/msg_cheat_amount.h"
#include "common/protocol/client/message/cheats/msg_cheat_complete_bundle.h"
#include "common/protocol/client/message/community/msg_claim_set.h"
#include "common/protocol/client/message/community/msg_donate_gold.h"
#include "common/protocol/client/message/community/msg_donate_item.h"
#include "tests/protocol/support/socket_test.h"

namespace
{
using Protocol::Client::Message::ClaimSet;
using Protocol::Client::Message::DonateGold;
using Protocol::Client::Message::DonateItem;
using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::Cheats::Cheat;
using Protocol::Client::Message::Cheats::CheatAmount;
using Protocol::Client::Message::Cheats::CompleteBundle;

class ClientCheatsMessagesTest : public tests::SocketTest {};

class ClientCommunityMessagesTest : public tests::SocketTest {};
} // namespace

// -------------------------------------------------- Centro comunitario

// Comprueba que donar un ítem llegue con ítem, cantidad y calidad.
TEST_F(ClientCommunityMessagesTest, DonateItemKeepsItemQuantityAndQuality)
{
	client_protocol.send_message(
		DonateItem{ "cauliflower", 2, Quality::GOOD });
	auto msg = server_protocol.recv_message();
	auto *donate = dynamic_cast<DonateItem *>(msg.get());

	ASSERT_NE(donate, nullptr);
	EXPECT_EQ(donate->get_opcode(), Opcode::DONATE_ITEM);
	EXPECT_EQ(donate->get_item_id(), "cauliflower");
	EXPECT_EQ(donate->get_quantity(), 2);
	EXPECT_EQ(donate->get_quality(), Quality::GOOD);
}

// Comprueba que donar oro llegue con el monto.
TEST_F(ClientCommunityMessagesTest, DonateGoldKeepsAmount)
{
	client_protocol.send_message(DonateGold{ 2500 });
	auto msg = server_protocol.recv_message();
	auto *donate = dynamic_cast<DonateGold *>(msg.get());

	ASSERT_NE(donate, nullptr);
	EXPECT_EQ(donate->get_opcode(), Opcode::DONATE_GOLD);
	EXPECT_EQ(donate->get_amount(), 2500);
}

// Comprueba que reclamar un set llegue con el id del set.
TEST_F(ClientCommunityMessagesTest, ClaimSetKeepsSetId)
{
	client_protocol.send_message(ClaimSet{ "spring_crops" });
	auto msg = server_protocol.recv_message();
	auto *claim = dynamic_cast<ClaimSet *>(msg.get());

	ASSERT_NE(claim, nullptr);
	EXPECT_EQ(claim->get_opcode(), Opcode::CLAIM_SET);
	EXPECT_EQ(claim->get_set_id(), "spring_crops");
}

// ------------------------------------------------------------ Cheats

// Comprueba que el cheat de oro llegue con el monto.
TEST_F(ClientCheatsMessagesTest, CheatGoldKeepsAmount)
{
	client_protocol.send_message(CheatAmount{ Opcode::CHEAT_GOLD, 1000 });
	auto msg = server_protocol.recv_message();
	auto *cheat = dynamic_cast<CheatAmount *>(msg.get());

	ASSERT_NE(cheat, nullptr);
	EXPECT_EQ(cheat->get_opcode(), Opcode::CHEAT_GOLD);
	EXPECT_EQ(cheat->get_amount(), 1000);
}

// Comprueba que completar un set llegue con el id del set.
TEST_F(ClientCheatsMessagesTest, CompleteBundleKeepsBundleId)
{
	client_protocol.send_message(CompleteBundle{ "animal_products" });
	auto msg = server_protocol.recv_message();
	auto *cheat = dynamic_cast<CompleteBundle *>(msg.get());

	ASSERT_NE(cheat, nullptr);
	EXPECT_EQ(cheat->get_opcode(), Opcode::CHEAT_COMPLETE_BUNDLE);
	EXPECT_EQ(cheat->get_bundle_id(), "animal_products");
}

// Comprueba que cada cheat sin datos llegue con su opcode (comparten la
// clase Cheat, así que lo único que los distingue es el opcode).
TEST_F(ClientCheatsMessagesTest, CheatsWithoutDataKeepTheirOpcode)
{
	const std::vector<Opcode> cheats = {
		Opcode::CHEAT_HEALTH,
		Opcode::CHEAT_ENERGY,
		Opcode::CHEAT_COMPLETE_ALL_BUNDLES,
		Opcode::CHEAT_NEXT_DUNGEON_LEVEL,
		Opcode::CHEAT_CARE_ALL_CROPS,
		Opcode::CHEAT_CARE_ALL_ANIMALS,
		Opcode::CHEAT_ADVANCE_DAY,
	};

	for (Opcode opcode : cheats) {
		client_protocol.send_message(Cheat{ opcode });
		auto msg = server_protocol.recv_message();
		auto *cheat = dynamic_cast<Cheat *>(msg.get());

		ASSERT_NE(cheat, nullptr);
		EXPECT_EQ(cheat->get_opcode(), opcode);
	}
}
