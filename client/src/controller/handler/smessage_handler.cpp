#include "smessage_handler.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_map_preview.h"
#include "common/protocol/server/message/msg_multiplayer_code.h"
#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_player_action.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_community_status_update.h"
#include "common/protocol/server/message/msg_community_status_open.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"
#include "common/protocol/server/message/msg_container_open.h"
#include "common/protocol/server/message/msg_player_locations.h"
#include "common/protocol/server/message/msg_world_overview.h"

using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::ChatUpdate;
using Protocol::Server::Message::GiftOffer;
using Protocol::Server::Message::MapLayout;
using Protocol::Server::Message::MultiplayerCode;
using Protocol::Server::Message::Characters;
using Protocol::Server::Message::PlayerInventory;
using Protocol::Server::Message::PlayerAction;
using Protocol::Server::Message::PlayerStats;
using Protocol::Server::Message::WorldSnapshot;
using Protocol::Server::Message::PlayerLocations;
using Protocol::Server::Message::WorldOverview;
using Protocol::Server::Message::MapPreview;
using Protocol::Server::Message::CommunityStatusUpdate;
using Protocol::Server::Message::DungeonChests;
using Protocol::Server::Message::ContainerOpen;

SmessageHandler::SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
				 WorldState &world_state, SoundManager &sounds)
	: server_messages(server_msgs)
	, world_state(world_state)
	, world_sounds(sounds, world_state)
	, handlers{
		{ Opcode::WELCOME,
		  [this](const ServerMsg &m) { handle_welcome(m); } },
		{ Opcode::CHARACTERS,
		  [this](const ServerMsg &m) { handle_characters(m); } },
		{ Opcode::MAP,
		  [this](const ServerMsg &m) { handle_map_layout(m); } },
		{ Opcode::WORLD_SNAPSHOT,
		  [this](const ServerMsg &m) { handle_world_snapshot(m); } },
		{ Opcode::WORLD_OVERVIEW,
		  [this](const ServerMsg &m) { handle_world_overview(m); } },
		{ Opcode::MAP_PREVIEW,
		  [this](const ServerMsg &m) { handle_map_preview(m); } },
		{ Opcode::PLAYER_LOCATIONS,
		  [this](const ServerMsg &m) { handle_player_locations(m); } },
		{ Opcode::PLAYER_ACTION,
		  [this](const ServerMsg &m) { handle_player_action(m); } },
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
		{ Opcode::CONTAINER_OPEN,
		  [this](const ServerMsg &m) { handle_container_open(m); } },
		{ Opcode::CONTAINER_CLOSE,
		  [this](const ServerMsg &) { handle_container_close(); } },
		{ Opcode::GIFT_OFFER,
		  [this](const ServerMsg &m) { handle_gift_offer(m); } },
		{ Opcode::GIFT_CANCELLED,
		  [this](const ServerMsg &) { handle_gift_cancelled(); } },
		{ Opcode::SLEEP_CONFIRM,
		  [this](const ServerMsg &) { handle_sleep_confirm(); } },
		{ Opcode::GAME_COMPLETED,
		  [this](const ServerMsg &) { handle_game_completed(); } },
	}
	, got_stats(false)
	, got_snapshot(false)
	, got_chests(false)
	, got_community(false)
{
}

void SmessageHandler::handle_chat_update(const ServerMsg &msg)
{
	const auto &chat = static_cast<const ChatUpdate &>(msg);
	world_state.chat().add_message(chat.get_sender_name(), chat.get_text());
	world_sounds.on_chat(chat.get_sender_name(), chat.get_text());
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
	const PlayersState &players = world_state.players();
	if (players.has_local_character()) {
		world_state.chat().set_own_name(players.local_character().name);
	}
}

void SmessageHandler::handle_map_layout(const ServerMsg &msg)
{
	const auto &map = static_cast<const MapLayout &>(msg);
	world_state.map().update(map.get_width(), map.get_height(),
				 map.get_tiles(), map.get_overlays(),
				 map.get_elements());
	world_sounds.on_map_loaded();
}

void SmessageHandler::handle_dungeon_chests(const ServerMsg &msg)
{
	const auto &chests = static_cast<const DungeonChests &>(msg);
	const std::vector<DungeonChestState> old_chests =
		world_state.map().get_dungeon_chests();
	const bool first = !got_chests;
	got_chests = true;

	world_state.map().update_dungeon_chests(chests.get_chests());
	if (!first) {
		world_sounds.on_chests_changed(old_chests);
	}
}

void SmessageHandler::check_new_day(uint32_t old_day, bool first)
{
	uint32_t day = world_state.get_game_time().day;
	if (!first && day != old_day) {
		world_state.sleep().start_day();
	}
}

SnapshotBefore SmessageHandler::capture_snapshot() const
{
	const PlayersState &players = world_state.players();
	SnapshotBefore before{ world_state.map().get_tilled_tiles(),
			       world_state.map().get_enemies(),
			       world_state.map().get_traps(),
			       players.has_local(),
			       0,
			       0 };
	if (before.had_local) {
		before.local_x = players.get_local().get_x();
		before.local_y = players.get_local().get_y();
	}
	return before;
}

void SmessageHandler::handle_world_snapshot(const ServerMsg &msg)
{
	const auto &snapshot = static_cast<const WorldSnapshot &>(msg);

	const bool first = !got_snapshot;
	const bool new_map = world_state.map().has_changed();
	got_snapshot = true;
	if (first) {
		world_sounds.on_first_snapshot();
	}

	const SnapshotBefore before = capture_snapshot();

	const uint32_t old_day = world_state.get_game_time().day;
	world_state.update_game_time(snapshot.get_game_time());
	check_new_day(old_day, first);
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

	if (!first && !new_map) {
		world_sounds.on_snapshot(before);
	}
}

void SmessageHandler::handle_world_overview(const ServerMsg &msg)
{
	const auto &overview = static_cast<const WorldOverview &>(msg);
	world_state.world_map().set_overview(overview.get_maps(),
					     overview.get_points());
}

void SmessageHandler::handle_map_preview(const ServerMsg &msg)
{
	const auto &preview = static_cast<const MapPreview &>(msg);
	world_state.world_map().set_preview(
		preview.get_map_id(), preview.get_width(), preview.get_height(),
		preview.get_tiles(), preview.get_overlays(),
		preview.get_elements());
}

void SmessageHandler::handle_player_locations(const ServerMsg &msg)
{
	const auto &locations = static_cast<const PlayerLocations &>(msg);
	world_state.world_map().set_locations(locations.get_locations());
}

void SmessageHandler::handle_player_action(const ServerMsg &msg)
{
	const auto &player_action = static_cast<const PlayerAction &>(msg);
	ToolAction action = tool_action_of(player_action.get_item_id());
	if (action != ToolAction::NONE) {
		world_state.players().start_tool_use(
			player_action.get_player_id(), action);
	}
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
	const Stats old_stats = world_state.get_stats();
	const bool first = !got_stats;
	got_stats = true;

	world_state.update_stats(stats_msg.get_stats());
	if (!first) {
		world_sounds.on_stats_changed(old_stats);
		if (world_state.get_stats().health < old_stats.health) {
			world_state.players().local_took_hit();
		}
	}
}

void SmessageHandler::handle_multiplayer_code(const ServerMsg &msg)
{
	const auto &code_msg = static_cast<const MultiplayerCode &>(msg);
	world_state.dialogs().show_multiplayer_code(code_msg.get_code());
}

void SmessageHandler::handle_community_status_update(const ServerMsg &msg)
{
	const auto &community_msg =
		static_cast<const CommunityStatusUpdate &>(msg);
	const std::vector<CommunitySet> old_sets =
		world_state.community().get_sets();
	const bool first = !got_community;
	got_community = true;

	world_state.community().update_sets(community_msg.get_sets());
	if (!first) {
		world_sounds.on_community_changed(old_sets);
	}
}

void SmessageHandler::handle_container_open(const ServerMsg &msg)
{
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;

	const auto &container = static_cast<const ContainerOpen &>(msg);
	const std::vector<ItemSlot> &received = container.get_inventory();
	std::vector<InventorySlot> slots;
	slots.reserve(received.size());
	std::transform(received.begin(), received.end(),
		       std::back_inserter(slots), [](const ItemSlot &slot) {
			       return InventorySlot{ slot.name, slot.quantity,
						     slot.quality };
		       });

	if (!world_state.chest().is_open()) {
		world_sounds.on_chest_opened();
	}
	world_state.chest().open(container.get_tile(), slots);
}

void SmessageHandler::handle_container_close()
{
	world_state.chest().close();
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
	world_state.dialogs().ask_sleep(math::Coordinate{});
}

void SmessageHandler::handle_game_completed()
{
	world_state.dialogs().complete_game();
	world_sounds.on_game_completed();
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
