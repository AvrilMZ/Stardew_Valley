#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "common/quality.h"
#include "common/community_kill_condition.h"
#include "common/community_requirement_kind.h"
#include "common/protocol/server/opcode.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_community_status_open.h"
#include "common/protocol/server/message/msg_community_status_update.h"
#include "common/protocol/server/message/msg_container_close.h"
#include "common/protocol/server/message/msg_container_open.h"
#include "common/protocol/server/message/msg_game_completed.h"
#include "common/protocol/server/message/msg_gift_cancelled.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"
#include "common/protocol/server/message/msg_sleep_confirm.h"
#include "tests/protocol/support/socket_test.h"

namespace
{
using Protocol::Server::Message::ChatUpdate;
using Protocol::Server::Message::CommunityStatusOpen;
using Protocol::Server::Message::CommunityStatusUpdate;
using Protocol::Server::Message::ContainerClose;
using Protocol::Server::Message::ContainerOpen;
using Protocol::Server::Message::GameCompleted;
using Protocol::Server::Message::GiftCancelled;
using Protocol::Server::Message::GiftOffer;
using Protocol::Server::Message::MultiplayerCode;
using Protocol::Server::Message::Opcode;
using Protocol::Server::Message::SleepConfirm;
using Protocol::Server::Message::DTO::CommunitySet;
using Protocol::Server::Message::DTO::ItemSlot;

class ServerGameMessagesTest : public tests::SocketTest {};
} // namespace

// ------------------------------------------------------------- Chat

// Comprueba que el chat llegue con quién lo mandó y el texto.
TEST_F(ServerGameMessagesTest, ChatUpdateKeepsSenderAndText)
{
	server_protocol.send_message(ChatUpdate{ "avril", "ya regué todo" });
	auto msg = client_protocol.recv_message();
	auto *chat = dynamic_cast<ChatUpdate *>(msg.get());

	ASSERT_NE(chat, nullptr);
	EXPECT_EQ(chat->get_opcode(), Opcode::CHAT);
	EXPECT_EQ(chat->get_sender_name(), "avril");
	EXPECT_EQ(chat->get_text(), "ya regué todo");
}

// Comprueba que el código multiplayer llegue igual.
TEST_F(ServerGameMessagesTest, MultiplayerCodeKeepsCode)
{
	server_protocol.send_message(MultiplayerCode{ "X9K2" });
	auto msg = client_protocol.recv_message();
	auto *code = dynamic_cast<MultiplayerCode *>(msg.get());

	ASSERT_NE(code, nullptr);
	EXPECT_EQ(code->get_opcode(), Opcode::MULTIPLAYER_CODE);
	EXPECT_EQ(code->get_code(), "X9K2");
}

// ----------------------------------------------------------- Regalos

// Comprueba que la oferta de regalo llegue con id, quién regala y el ítem.
TEST_F(ServerGameMessagesTest, GiftOfferKeepsOfferSenderAndItem)
{
	server_protocol.send_message(GiftOffer{ 42, "lourdes", "diamond" });
	auto msg = client_protocol.recv_message();
	auto *offer = dynamic_cast<GiftOffer *>(msg.get());

	ASSERT_NE(offer, nullptr);
	EXPECT_EQ(offer->get_opcode(), Opcode::GIFT_OFFER);
	EXPECT_EQ(offer->get_offer_id(), 42u);
	EXPECT_EQ(offer->get_sender(), "lourdes");
	EXPECT_EQ(offer->get_offered_item(), "diamond");
}

// Comprueba que el aviso de regalo cancelado llegue al cliente (lo manda el
// server cuando quien regalaba se desconecta).
TEST_F(ServerGameMessagesTest, GiftCancelledKeepsOpcode)
{
	server_protocol.send_message(GiftCancelled{});
	auto msg = client_protocol.recv_message();
	auto *cancelled = dynamic_cast<GiftCancelled *>(msg.get());

	ASSERT_NE(cancelled, nullptr);
	EXPECT_EQ(cancelled->get_opcode(), Opcode::GIFT_CANCELLED);
}

// ------------------------------------------------------------ Cofres

// Comprueba que al abrir un cofre llegue su contenido, con slots vacíos.
TEST_F(ServerGameMessagesTest, ContainerOpenKeepsInventory)
{
	const std::vector<ItemSlot> chest = {
		{ "wood", 99, Quality::BASE },
		{ "", 0, Quality::BASE },
	};

	server_protocol.send_message(
		ContainerOpen{ math::Coordinate(3, 4), chest });
	auto msg = client_protocol.recv_message();
	auto *open = dynamic_cast<ContainerOpen *>(msg.get());

	ASSERT_NE(open, nullptr);
	EXPECT_EQ(open->get_opcode(), Opcode::CONTAINER_OPEN);
	EXPECT_EQ(open->get_inventory(), chest);
}

// Comprueba que el cierre del cofre llegue con su opcode.
TEST_F(ServerGameMessagesTest, ContainerCloseKeepsOpcode)
{
	server_protocol.send_message(ContainerClose{});
	auto msg = client_protocol.recv_message();
	auto *close = dynamic_cast<ContainerClose *>(msg.get());

	ASSERT_NE(close, nullptr);
	EXPECT_EQ(close->get_opcode(), Opcode::CONTAINER_CLOSE);
}

// ------------------------------------------------ Centro comunitario

// Comprueba que el estado del centro comunitario llegue con cada set y sus
// requisitos, incluido un set sin requisitos.
TEST_F(ServerGameMessagesTest, CommunityStatusUpdateKeepsSetsAndRequirements)
{
	const std::vector<CommunitySet> sets = {
		{ "spring_crops",
		  "Spring Crops",
		  false,
		  false,
		  {
			  { CommunityRequirementKind::Item, "parsnip",
			    Quality::GOOD, 1, 5, CommunityKillCondition::None,
			    false },
			  { CommunityRequirementKind::KillEnemy, "vampire",
			    Quality::BASE, 2, 2,
			    CommunityKillCondition::SamePair, true },
		  } },
		{ "empty", "Sin requisitos", true, true, {} },
	};

	server_protocol.send_message(CommunityStatusUpdate{ sets });
	auto msg = client_protocol.recv_message();
	auto *status = dynamic_cast<CommunityStatusUpdate *>(msg.get());

	ASSERT_NE(status, nullptr);
	EXPECT_EQ(status->get_opcode(), Opcode::COMMUNITY_STATUS_UPDATE);
	EXPECT_EQ(status->get_sets(), sets);
}

// Comprueba que la orden de abrir el popup del centro llegue con su opcode.
TEST_F(ServerGameMessagesTest, CommunityStatusOpenKeepsOpcode)
{
	server_protocol.send_message(CommunityStatusOpen{});
	auto msg = client_protocol.recv_message();
	auto *open = dynamic_cast<CommunityStatusOpen *>(msg.get());

	ASSERT_NE(open, nullptr);
	EXPECT_EQ(open->get_opcode(), Opcode::COMMUNITY_STATUS_OPEN);
}

// ------------------------------------------------------- Fin del día

// Comprueba que la pregunta de ir a dormir llegue con su opcode.
TEST_F(ServerGameMessagesTest, SleepConfirmKeepsOpcode)
{
	server_protocol.send_message(SleepConfirm{});
	auto msg = client_protocol.recv_message();
	auto *sleep = dynamic_cast<SleepConfirm *>(msg.get());

	ASSERT_NE(sleep, nullptr);
	EXPECT_EQ(sleep->get_opcode(), Opcode::SLEEP_CONFIRM);
}

// Comprueba que el aviso de juego completado llegue con su opcode.
TEST_F(ServerGameMessagesTest, GameCompletedKeepsOpcode)
{
	server_protocol.send_message(GameCompleted{});
	auto msg = client_protocol.recv_message();
	auto *completed = dynamic_cast<GameCompleted *>(msg.get());

	ASSERT_NE(completed, nullptr);
	EXPECT_EQ(completed->get_opcode(), Opcode::GAME_COMPLETED);
}
