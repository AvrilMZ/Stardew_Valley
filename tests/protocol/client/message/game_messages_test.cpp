#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <stdexcept>

#include "common/direction.h"
#include "common/quality.h"
#include "common/math/coordinate.h"
#include "common/protocol/client/opcode.h"
#include "common/protocol/client/message/msg_chat_private.h"
#include "common/protocol/client/message/msg_chat_public.h"
#include "common/protocol/client/message/msg_container_close.h"
#include "common/protocol/client/message/msg_container_move_item.h"
#include "common/protocol/client/message/msg_day_ok.h"
#include "common/protocol/client/message/msg_gift_response.h"
#include "common/protocol/client/message/msg_map_toggle.h"
#include "common/protocol/client/message/msg_market_buy.h"
#include "common/protocol/client/message/msg_market_sell.h"
#include "common/protocol/client/message/msg_market_stock.h"
#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_item.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "common/protocol/client/message/msg_request_multiplayer_code.h"
#include "common/protocol/client/message/msg_select_slot.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "tests/protocol/support/socket_test.h"

namespace
{
using Protocol::Client::Message::Buy;
using Protocol::Client::Message::ChatPrivate;
using Protocol::Client::Message::ChatPublic;
using Protocol::Client::Message::ContainerClose;
using Protocol::Client::Message::ContainerMoveItem;
using Protocol::Client::Message::DayOK;
using Protocol::Client::Message::GiftResponse;
using Protocol::Client::Message::MapToggle;
using Protocol::Client::Message::Move;
using Protocol::Client::Message::MoveItem;
using Protocol::Client::Message::Opcode;
using Protocol::Client::Message::RequestMultiplayerCode;
using Protocol::Client::Message::SelectSlot;
using Protocol::Client::Message::Sell;
using Protocol::Client::Message::Stock;
using Protocol::Client::Message::StopMove;
using Protocol::Client::Message::TileAction;

class ClientGameMessagesTest : public tests::SocketTest {};
} // namespace

// ------------------------------------------------------- Movimiento

// Comprueba que el movimiento llegue con la dirección.
TEST_F(ClientGameMessagesTest, MoveKeepsDirection)
{
	client_protocol.send_message(Move{ common::Direction::LEFT });
	auto msg = server_protocol.recv_message();
	auto *move = dynamic_cast<Move *>(msg.get());

	ASSERT_NE(move, nullptr);
	EXPECT_EQ(move->get_opcode(), Opcode::MOVE);
	EXPECT_EQ(move->get_direction(), common::Direction::LEFT);
}

// Comprueba que frenar llegue con su opcode.
TEST_F(ClientGameMessagesTest, StopMoveKeepsOpcode)
{
	client_protocol.send_message(StopMove{});
	auto msg = server_protocol.recv_message();
	auto *stop = dynamic_cast<StopMove *>(msg.get());

	ASSERT_NE(stop, nullptr);
	EXPECT_EQ(stop->get_opcode(), Opcode::STOP_MOVE);
}

// ------------------------------------------------------------- Chat

// Comprueba que el chat privado llegue con destinatario y texto.
TEST_F(ClientGameMessagesTest, ChatPrivateKeepsTargetAndText)
{
	client_protocol.send_message(
		ChatPrivate{ "sofi", "hola, ¿venís a la mina?" });
	auto msg = server_protocol.recv_message();
	auto *chat = dynamic_cast<ChatPrivate *>(msg.get());

	ASSERT_NE(chat, nullptr);
	EXPECT_EQ(chat->get_opcode(), Opcode::CHAT_PRIVATE);
	EXPECT_EQ(chat->get_target(), "sofi");
	EXPECT_EQ(chat->get_text(), "hola, ¿venís a la mina?");
}

// Comprueba que el chat público llegue con el texto.
TEST_F(ClientGameMessagesTest, ChatPublicKeepsText)
{
	client_protocol.send_message(ChatPublic{ "buenas a todos" });
	auto msg = server_protocol.recv_message();
	auto *chat = dynamic_cast<ChatPublic *>(msg.get());

	ASSERT_NE(chat, nullptr);
	EXPECT_EQ(chat->get_opcode(), Opcode::CHAT_PUBLIC);
	EXPECT_EQ(chat->get_text(), "buenas a todos");
}

// Comprueba que un texto vacío no rompan el mensaje siguiente.
TEST_F(ClientGameMessagesTest, EmptyChatDoesNotBreakNextMessage)
{
	client_protocol.send_message(ChatPublic{ "" });
	client_protocol.send_message(SelectSlot{ 7 });
	auto first = server_protocol.recv_message();
	auto second = server_protocol.recv_message();
	auto *chat = dynamic_cast<ChatPublic *>(first.get());
	auto *slot = dynamic_cast<SelectSlot *>(second.get());

	ASSERT_NE(chat, nullptr);
	ASSERT_NE(slot, nullptr);
	EXPECT_EQ(chat->get_text(), "");
	EXPECT_EQ(slot->get_slot(), 7);
}

// ------------------------------------------------------- Inventario

// Comprueba que elegir slot llegue con el número de slot.
TEST_F(ClientGameMessagesTest, SelectSlotKeepsSlot)
{
	client_protocol.send_message(SelectSlot{ 11 });
	auto msg = server_protocol.recv_message();
	auto *select = dynamic_cast<SelectSlot *>(msg.get());

	ASSERT_NE(select, nullptr);
	EXPECT_EQ(select->get_opcode(), Opcode::SELECT_SLOT);
	EXPECT_EQ(select->get_slot(), 11);
}

// Comprueba que mover un ítem del inventario llegue con origen y destino.
TEST_F(ClientGameMessagesTest, MoveItemKeepsSlots)
{
	client_protocol.send_message(MoveItem{ 2, 9 });
	auto msg = server_protocol.recv_message();
	auto *move = dynamic_cast<MoveItem *>(msg.get());

	ASSERT_NE(move, nullptr);
	EXPECT_EQ(move->get_opcode(), Opcode::MOVE_ITEM);
	EXPECT_EQ(move->get_from(), 2);
	EXPECT_EQ(move->get_to(), 9);
}

// -------------------------------------------------- Clicks en el mapa

// Comprueba que el click izquierdo llegue como USE_ITEM con la coordenada.
TEST_F(ClientGameMessagesTest, UseItemKeepsCoordinate)
{
	client_protocol.send_message(
		TileAction{ Opcode::USE_ITEM, math::Coordinate{ 12, 34 } });
	auto msg = server_protocol.recv_message();
	auto *action = dynamic_cast<TileAction *>(msg.get());

	ASSERT_NE(action, nullptr);
	EXPECT_EQ(action->get_opcode(), Opcode::USE_ITEM);
	EXPECT_EQ(action->get_coordinate(), (math::Coordinate{ 12, 34 }));
}

// Comprueba que el click derecho llegue como INTERACT con la coordenada.
TEST_F(ClientGameMessagesTest, InteractKeepsCoordinate)
{
	client_protocol.send_message(
		TileAction{ Opcode::INTERACT, math::Coordinate{ 0, 70 } });
	auto msg = server_protocol.recv_message();
	auto *action = dynamic_cast<TileAction *>(msg.get());

	ASSERT_NE(action, nullptr);
	EXPECT_EQ(action->get_opcode(), Opcode::INTERACT);
	EXPECT_EQ(action->get_coordinate(), (math::Coordinate{ 0, 70 }));
}

// ---------------------------------------------------------- Comercio

// Comprueba que comprar llegue con ítem y cantidad.
TEST_F(ClientGameMessagesTest, BuyKeepsItemAndQuantity)
{
	client_protocol.send_message(Buy{ "parsnip_seeds", 300 });
	auto msg = server_protocol.recv_message();
	auto *buy = dynamic_cast<Buy *>(msg.get());

	ASSERT_NE(buy, nullptr);
	EXPECT_EQ(buy->get_opcode(), Opcode::BUY);
	EXPECT_EQ(buy->get_item_id(), "parsnip_seeds");
	EXPECT_EQ(buy->get_quantity(), 300);
}

// Comprueba que vender llegue con ítem, cantidad y calidad.
TEST_F(ClientGameMessagesTest, SellKeepsItemQuantityAndQuality)
{
	client_protocol.send_message(Sell{ "parsnip", 5, Quality::EXCELLENT });
	auto msg = server_protocol.recv_message();
	auto *sell = dynamic_cast<Sell *>(msg.get());

	ASSERT_NE(sell, nullptr);
	EXPECT_EQ(sell->get_opcode(), Opcode::SELL);
	EXPECT_EQ(sell->get_item_id(), "parsnip");
	EXPECT_EQ(sell->get_quantity(), 5);
	EXPECT_EQ(sell->get_quality(), Quality::EXCELLENT);
}

// Comprueba que pedir el stock del vendedor llegue con su opcode.
TEST_F(ClientGameMessagesTest, StockKeepsOpcode)
{
	client_protocol.send_message(Stock{});
	auto msg = server_protocol.recv_message();
	auto *stock = dynamic_cast<Stock *>(msg.get());

	ASSERT_NE(stock, nullptr);
	EXPECT_EQ(stock->get_opcode(), Opcode::STOCK);
}

// ----------------------------------------------------------- Regalos

// Comprueba que aceptar un regalo llegue con el id de la oferta.
TEST_F(ClientGameMessagesTest, GiftResponseKeepsAcceptedOffer)
{
	client_protocol.send_message(GiftResponse{ 70000, true });
	auto msg = server_protocol.recv_message();
	auto *response = dynamic_cast<GiftResponse *>(msg.get());

	ASSERT_NE(response, nullptr);
	EXPECT_EQ(response->get_opcode(), Opcode::GIFT_RESPONSE);
	EXPECT_EQ(response->get_offer_id(), 70000u);
	EXPECT_TRUE(response->is_accepted());
}

// Comprueba que rechazar un regalo llegue como rechazado.
TEST_F(ClientGameMessagesTest, GiftResponseKeepsRejectedOffer)
{
	client_protocol.send_message(GiftResponse{ 1, false });
	auto msg = server_protocol.recv_message();
	auto *response = dynamic_cast<GiftResponse *>(msg.get());

	ASSERT_NE(response, nullptr);
	EXPECT_EQ(response->get_offer_id(), 1u);
	EXPECT_FALSE(response->is_accepted());
}

// ------------------------------------------------------------ Cofres

// Comprueba que mover un ítem en el cofre llegue con lados, slots y cantidad.
TEST_F(ClientGameMessagesTest, ContainerMoveItemKeepsSidesSlotsAndQuantity)
{
	using Side = ContainerMoveItem::Side;

	client_protocol.send_message(ContainerMoveItem{
		Side::INVENTORY, 3, Side::CONTAINER, 20, 4 });
	auto msg = server_protocol.recv_message();
	auto *move = dynamic_cast<ContainerMoveItem *>(msg.get());

	ASSERT_NE(move, nullptr);
	EXPECT_EQ(move->get_opcode(), Opcode::CONTAINER_MOVE_ITEM);
	EXPECT_EQ(move->from_side(), Side::INVENTORY);
	EXPECT_EQ(move->from_slot(), 3);
	EXPECT_EQ(move->to_side(), Side::CONTAINER);
	EXPECT_EQ(move->to_slot(), 20);
	EXPECT_EQ(move->quantity(), 4);
}

// Comprueba que cerrar el cofre llegue con su opcode.
TEST_F(ClientGameMessagesTest, ContainerCloseKeepsOpcode)
{
	client_protocol.send_message(ContainerClose{});
	auto msg = server_protocol.recv_message();
	auto *close = dynamic_cast<ContainerClose *>(msg.get());

	ASSERT_NE(close, nullptr);
	EXPECT_EQ(close->get_opcode(), Opcode::CONTAINER_CLOSE);
}

// ------------------------------------------------------------- Otros

// Comprueba que abrir y cerrar el mapa general mantengan su opcode.
TEST_F(ClientGameMessagesTest, MapToggleKeepsOpenAndClose)
{
	client_protocol.send_message(MapToggle{ Opcode::MAP_OPEN });
	client_protocol.send_message(MapToggle{ Opcode::MAP_CLOSE });
	auto first = server_protocol.recv_message();
	auto second = server_protocol.recv_message();
	auto *open = dynamic_cast<MapToggle *>(first.get());
	auto *close = dynamic_cast<MapToggle *>(second.get());

	ASSERT_NE(open, nullptr);
	ASSERT_NE(close, nullptr);
	EXPECT_EQ(open->get_opcode(), Opcode::MAP_OPEN);
	EXPECT_EQ(close->get_opcode(), Opcode::MAP_CLOSE);
}

// Comprueba que confirmar el fin del día llegue con su opcode.
TEST_F(ClientGameMessagesTest, DayOkKeepsOpcode)
{
	client_protocol.send_message(DayOK{});
	auto msg = server_protocol.recv_message();
	auto *day_ok = dynamic_cast<DayOK *>(msg.get());

	ASSERT_NE(day_ok, nullptr);
	EXPECT_EQ(day_ok->get_opcode(), Opcode::DAY_OK);
}

// Comprueba que pedir el código multiplayer llegue con su opcode.
TEST_F(ClientGameMessagesTest, RequestMultiplayerCodeKeepsOpcode)
{
	client_protocol.send_message(RequestMultiplayerCode{});
	auto msg = server_protocol.recv_message();
	auto *request = dynamic_cast<RequestMultiplayerCode *>(msg.get());

	ASSERT_NE(request, nullptr);
	EXPECT_EQ(request->get_opcode(), Opcode::MULTIPLAYER_CODE);
}

// Comprueba que un opcode que el server no conoce se rechace.
TEST_F(ClientGameMessagesTest, UnknownOpcodeThrows)
{
	const uint8_t unknown_opcode = 0xFF;

	client.sendall(&unknown_opcode, sizeof(unknown_opcode));

	EXPECT_THROW(server_protocol.recv_message(), std::runtime_error);
}
