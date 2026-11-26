#include "smessage_handler.h"

#include <cstdint>
#include <stdexcept>
#include <vector>

#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"
#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_community_status_update.h"
#include "common/protocol/server/message/msg_community_status_open.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"

using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::ChatUpdate;
using Protocol::Server::Message::GiftOffer;
using Protocol::Server::Message::MapLayout;
using Protocol::Server::Message::MultiplayerCode;
using Protocol::Server::Message::Characters;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerStats;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::CommunityStatusUpdate;
using Protocol::Server::Message::DungeonChests;

SmessageHandler::SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
				 WorldState &world_state)
	: server_messages(server_msgs)
	, world_state(world_state)
	, handlers{
		{ Opcode::WELCOME,
		  [this](const ServerMsg &m) { handle_welcome(m); } },
		{ Opcode::CHARACTERS,
		  [this](const ServerMsg &m) { handle_characters(m); } },
		{ Opcode::MAP,
		  [this](const ServerMsg &m) { handle_map_layout(m); } },
		{ Opcode::WORLD_SNAPSHOT,
		  [this](const ServerMsg &m) { handle_world_snapshot(m); } },
		{ Opcode::PLAYER_INVENTORY,
		  [this](const ServerMsg &m) { handle_player_inventory(m); } },
		{ Opcode::PLAYER_STATS,
		  [this](const ServerMsg &m) { handle_player_stats(m); } },
		{ Opcode::MULTIPLAYER_CODE,
		  [this](const ServerMsg &m) { handle_multiplayer_code(m); } },
		{ Opcode::CHAT,
		  [this](const ServerMsg &m) { handle_chat_update(m); } },
		{ Opcode::COMMUNITY_STATUS_UPDATE,
		  [this](const ServerMsg &m) {
			  handle_community_status_update(m);
		  } },
		{ Opcode::COMMUNITY_STATUS_OPEN,
		  [this](const ServerMsg &) {
			  handle_community_status_open();
		  } },
		{ Opcode::DUNGEON_CHESTS,
		  [this](const ServerMsg &m) { handle_dungeon_chests(m); } },
		{ Opcode::GIFT_OFFER,
		  [this](const ServerMsg &m) { handle_gift_offer(m); } },
		{ Opcode::GIFT_CANCELLED,
		  [this](const ServerMsg &) { handle_gift_cancelled(); } },
		{ Opcode::SLEEP_CONFIRM,
		  [this](const ServerMsg &) { handle_sleep_confirm(); } },
		{ Opcode::GAME_COMPLETED,
		  [this](const ServerMsg &) { handle_game_completed(); } },
	}
{
}

void SmessageHandler::handle_chat_update(const ServerMsg &msg)
{
	const auto &chat = static_cast<const ChatUpdate &>(msg);
	world_state.chat().add_message(chat.get_sender_name(), chat.get_text());
}

void SmessageHandler::handle_welcome(const ServerMsg &msg)
{
	const auto &welcome = static_cast<const Welcome &>(msg);
	world_state.players().set_local(welcome.get_player_id());
}

void SmessageHandler::handle_characters(const ServerMsg &msg)
{
	const auto &c_msg = static_cast<const Characters &>(msg);
	world_state.players().update_characters(c_msg.get_characters());
	const auto *own = world_state.players().get_local_character();
	if (own) {
		world_state.chat().set_own_name(own->name);
	}
}

void SmessageHandler::handle_map_layout(const ServerMsg &msg)
{
	const auto &map = static_cast<const MapLayout &>(msg);
	world_state.map().update(map.get_width(), map.get_height(),
				 map.get_tiles(), map.get_overlays(),
				 map.get_elements());
}

void SmessageHandler::handle_dungeon_chests(const ServerMsg &msg)
{
	const auto &chests = static_cast<const DungeonChests &>(msg);
	world_state.map().update_dungeon_chests(chests.get_chests());
}

void SmessageHandler::handle_world_snapshot(const ServerMsg &msg)
{
	const auto &snapshot = static_cast<const WorldSnapshot &>(msg);

	world_state.update_game_time(snapshot.get_game_time());
	world_state.map().update_mineral_tiles(snapshot.get_mineral_tiles());
	world_state.map().update_tilled_tiles(snapshot.get_tilled_tiles());
	world_state.map().update_enemies(snapshot.get_enemies());
	world_state.map().update_animals(snapshot.get_animals());
	world_state.map().update_traps(snapshot.get_traps());

	std::vector<uint16_t> present;
	for (const auto &p : snapshot.get_players()) {
		world_state.players().update(p.id, p.coordinate.x,
					     p.coordinate.y, p.direction,
					     p.is_moving);
		present.push_back(p.id);
	}
	world_state.players().remove_missing(present);
}

void SmessageHandler::handle_player_inventory(const ServerMsg &msg)
{
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;

	const auto &inv_msg = static_cast<const PlayerInventory &>(msg);
	world_state.inventory().select(inv_msg.get_selected_slot());
	const std::vector<ItemSlot> inventory = inv_msg.get_inventory();
	for (size_t i = 0; i < inventory.size(); i++) {
		ItemSlot slot = inventory[i];
		world_state.inventory().set_slot(i, slot.name, slot.quantity,
						 slot.quality);
	}
}

void SmessageHandler::handle_player_stats(const ServerMsg &msg)
{
	const auto &stats_msg = static_cast<const PlayerStats &>(msg);
	world_state.update_stats(stats_msg.get_stats());
}

void SmessageHandler::handle_multiplayer_code(const ServerMsg &msg)
{
	const auto &code_msg = static_cast<const MultiplayerCode &>(msg);
	world_state.set_multiplayer_code(code_msg.get_code());
}

void SmessageHandler::handle_community_status_update(const ServerMsg &msg)
{
	const auto &community_msg =
		static_cast<const CommunityStatusUpdate &>(msg);
	world_state.community().update_sets(community_msg.get_sets());
}

void SmessageHandler::handle_community_status_open()
{
	world_state.community().open();
}

void SmessageHandler::handle_gift_offer(const ServerMsg &msg)
{
	const auto &offer = static_cast<const GiftOffer &>(msg);
	world_state.dialogs().offer_gift(
		PendingGift{ offer.get_offer_id(), offer.get_sender(),
			     offer.get_offered_item() });
}

void SmessageHandler::handle_gift_cancelled()
{
	world_state.dialogs().close_gift();
}

void SmessageHandler::handle_sleep_confirm()
{
	// La coordenada no se usa: el server ya sabe cuál es la cama.
	world_state.dialogs().ask_sleep(math::Coordinate{});
}

void SmessageHandler::handle_game_completed()
{
	world_state.dialogs().complete_game();
}

void SmessageHandler::handle()
{
	std::shared_ptr<ServerMsg> msg;
	while (server_messages.try_pop(msg)) {
		const Opcode opcode = msg->get_opcode();
		const auto it = handlers.find(opcode);
		if (it == handlers.end()) {
			throw std::runtime_error("No handler found");
		}
		it->second(*msg);
	}
}
