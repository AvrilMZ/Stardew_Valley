#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

#include "server_protocol.h"
#include "common/socket.h"
#include "common/protocol/protocol_helpers.h"
#include "common/protocol/server/message/message.h"
#include "common/protocol/client/message/message.h"
#include "common/protocol/client/message/msg_day_ok.h"
#include "common/protocol/client/message/msg_move.h"
#include "common/protocol/client/message/msg_move_stop.h"
#include "common/protocol/client/message/msg_chat_private.h"
#include "common/protocol/client/message/msg_chat_public.h"
#include "common/protocol/client/message/msg_container_close.h"
#include "common/protocol/client/message/msg_container_move_item.h"
#include "common/protocol/client/message/msg_gift_response.h"
#include "common/protocol/client/message/msg_market_buy.h"
#include "common/protocol/client/message/msg_market_sell.h"
#include "common/protocol/client/message/msg_market_stock.h"
#include "common/protocol/client/message/msg_move_item.h"
#include "common/protocol/client/message/msg_request_multiplayer_code.h"
#include "common/protocol/client/message/msg_select_slot.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "common/protocol/client/message/msg_map_toggle.h"
#include "common/protocol/client/message/lobby/msg_create_match.h"
#include "common/protocol/client/message/lobby/msg_join_match.h"
#include "common/protocol/client/message/lobby/msg_list_matches.h"
#include "common/protocol/client/message/lobby/msg_list_worlds.h"
#include "common/protocol/client/message/lobby/msg_login.h"
#include "common/protocol/client/message/lobby/msg_resume_match.h"
#include "common/protocol/client/message/cheats/msg_cheat.h"
#include "common/protocol/client/message/cheats/msg_cheat_amount.h"
#include "common/protocol/client/message/cheats/msg_cheat_complete_bundle.h"
#include "common/protocol/client/message/community/msg_claim_set.h"
#include "common/protocol/client/message/community/msg_donate_gold.h"
#include "common/protocol/client/message/community/msg_donate_item.h"

using Protocol::Client::Message::MapToggle;
using Protocol::Client::Message::DayOK;
using Protocol::Client::Message::Move;
using Protocol::Client::Message::StopMove;
using Protocol::Client::Message::ChatPrivate;
using Protocol::Client::Message::ChatPublic;
using Protocol::Client::Message::ContainerClose;
using Protocol::Client::Message::ContainerMoveItem;
using Protocol::Client::Message::ChatPublic;
using Protocol::Client::Message::MoveItem;
using Protocol::Client::Message::RequestMultiplayerCode;
using Protocol::Client::Message::SelectSlot;
using Protocol::Client::Message::TileAction;
using Protocol::Client::Message::GiftResponse;
using Protocol::Client::Message::Buy;
using Protocol::Client::Message::Sell;
using Protocol::Client::Message::Stock;
using Protocol::Client::Message::ClaimSet;
using Protocol::Client::Message::DonateGold;
using Protocol::Client::Message::DonateItem;
using Protocol::Client::Message::Lobby::Login;
using Protocol::Client::Message::Lobby::CreateMatch;
using Protocol::Client::Message::Lobby::JoinMatch;
using Protocol::Client::Message::Lobby::ListMatches;
using Protocol::Client::Message::Lobby::ListWorlds;
using Protocol::Client::Message::Lobby::ResumeMatch;
using Protocol::Client::Message::Cheats::Cheat;
using Protocol::Client::Message::Cheats::CheatAmount;
using Protocol::Client::Message::Cheats::CompleteBundle;

namespace infrastructure::net
{

ServerProtocol::ServerProtocol(Socket &skt)
	: socket(skt)
	, deserializers({
		  // Lobby
		  { ClientOpcode::LOGIN, Login::deserialize },
		  { ClientOpcode::LIST_WORLDS, ListWorlds::deserialize },
		  { ClientOpcode::CREATE_MATCH, CreateMatch::deserialize },
		  { ClientOpcode::JOIN_MATCH, JoinMatch::deserialize },
		  { ClientOpcode::LIST_MATCHES, ListMatches::deserialize },
		  { ClientOpcode::RESUME_MATCH, ResumeMatch::deserialize },
		  // Game
		  { ClientOpcode::DAY_OK, DayOK::deserialize },
		  { ClientOpcode::MOVE, Move::deserialize },
		  { ClientOpcode::STOP_MOVE, StopMove::deserialize },
		  { ClientOpcode::CHAT_PRIVATE, ChatPrivate::deserialize },
		  { ClientOpcode::CHAT_PUBLIC, ChatPublic::deserialize },
		  { ClientOpcode::SELECT_SLOT, SelectSlot::deserialize },
		  { ClientOpcode::MOVE_ITEM, MoveItem::deserialize },
		  { ClientOpcode::INTERACT,
		    [](Socket &skt) {
			    return TileAction::deserialize(
				    skt, ClientOpcode::INTERACT);
		    } },
		  { ClientOpcode::USE_ITEM,
		    [](Socket &skt) {
			    return TileAction::deserialize(
				    skt, ClientOpcode::USE_ITEM);
		    } },
		  { ClientOpcode::MULTIPLAYER_CODE,
		    RequestMultiplayerCode::deserialize },
		  { ClientOpcode::BUY, Buy::deserialize },
		  { ClientOpcode::SELL, Sell::deserialize },
		  { ClientOpcode::STOCK, Stock::deserialize },
		  { ClientOpcode::GIFT_RESPONSE, GiftResponse::deserialize },
		  { ClientOpcode::CONTAINER_CLOSE,
		    ContainerClose::deserialize },
		  { ClientOpcode::CONTAINER_MOVE_ITEM,
		    ContainerMoveItem::deserialize },
		  { ClientOpcode::MAP_OPEN,
		    [](Socket &skt) {
			    return MapToggle::deserialize(
				    skt, ClientOpcode::MAP_OPEN);
		    } },
		  { ClientOpcode::MAP_CLOSE,
		    [](Socket &skt) {
			    return MapToggle::deserialize(
				    skt, ClientOpcode::MAP_CLOSE);
		    } },
		  // Community center
		  { ClientOpcode::CLAIM_SET, ClaimSet::deserialize },
		  { ClientOpcode::DONATE_GOLD, DonateGold::deserialize },
		  { ClientOpcode::DONATE_ITEM, DonateItem::deserialize },
		  // Cheats with quantity
		  { ClientOpcode::CHEAT_GOLD,
		    [](Socket &skt) {
			    return CheatAmount::deserialize(
				    skt, ClientOpcode::CHEAT_GOLD);
		    } },
		  // Cheat with text
		  { ClientOpcode::CHEAT_COMPLETE_BUNDLE,
		    CompleteBundle::deserialize },
		  // Cheats base
		  { ClientOpcode::CHEAT_HEALTH,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt, ClientOpcode::CHEAT_HEALTH);
		    } },
		  { ClientOpcode::CHEAT_ENERGY,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt, ClientOpcode::CHEAT_ENERGY);
		    } },
		  { ClientOpcode::CHEAT_COMPLETE_ALL_BUNDLES,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt,
				    ClientOpcode::CHEAT_COMPLETE_ALL_BUNDLES);
		    } },
		  { ClientOpcode::CHEAT_NEXT_DUNGEON_LEVEL,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt,
				    ClientOpcode::CHEAT_NEXT_DUNGEON_LEVEL);
		    } },
		  { ClientOpcode::CHEAT_CARE_ALL_CROPS,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt, ClientOpcode::CHEAT_CARE_ALL_CROPS);
		    } },
		  { ClientOpcode::CHEAT_CARE_ALL_ANIMALS,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt, ClientOpcode::CHEAT_CARE_ALL_ANIMALS);
		    } },
		  { ClientOpcode::CHEAT_ADVANCE_DAY,
		    [](Socket &skt) {
			    return Cheat::deserialize(
				    skt, ClientOpcode::CHEAT_ADVANCE_DAY);
		    } },
		  // ...
	  })
{
}

void ServerProtocol::send_message(const ServerMsg &server_msg)
{
	std::vector<uint8_t> serialized_msg = server_msg.serialize();
	Protocol::Helpers::send_buffer(socket, serialized_msg);
}

std::unique_ptr<ServerProtocol::ClientMsg> ServerProtocol::recv_message()
{
	ClientOpcode opcode = static_cast<ClientOpcode>(
		Protocol::Helpers::recv_uint8(socket));
	auto it = deserializers.find(opcode);
	if (it == deserializers.end()) {
		throw std::runtime_error(
			"Server does not identify Client message opcode");
	}
	auto message = it->second(socket);
	return message;
}

} // namespace infrastructure::net
