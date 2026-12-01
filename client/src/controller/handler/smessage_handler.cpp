#include "smessage_handler.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <chrono>
#include <iostream>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "client/src/sound/sound_constants.h"
#include "client/src/sound/sound_manager.h"
#include "common/config.h"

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

// Snapshots arrive faster than the player can take two steps.
constexpr auto STEP_GAP = std::chrono::milliseconds(300);
// Animal calls are background noise: one at a time, well separated.
constexpr auto ANIMAL_GAP = std::chrono::seconds(12);

SmessageHandler::SmessageHandler(Queue<std::shared_ptr<ServerMsg> > &server_msgs,
				 WorldState &world_state, SoundManager &sounds)
	: server_messages(server_msgs)
	, world_state(world_state)
	, sounds(sounds)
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
{
}

void SmessageHandler::handle_chat_update(const ServerMsg &msg)
{
	const auto &chat = static_cast<const ChatUpdate &>(msg);
	world_state.chat().add_message(chat.get_sender_name(), chat.get_text());

	// Market trades are confirmed only by a vendor chat message.
	const std::string &text = chat.get_text();
	const bool bought = text.starts_with("You bought ");
	const bool sold = text.starts_with("You sold ");
	if (bought) {
		sounds.play_next("purchase", SoundEvents::PURCHASE);
	} else if (sold) {
		sounds.play_next("sell", SoundEvents::SELL);
	} else if (chat.get_sender_name() !=
		   world_state.chat().get_own_name()) {
		sounds.play_next("dialogue", SoundEvents::DIALOGUE);
	}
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
	const std::string &track = world_state.map().is_dungeon() ?
					   SoundSheets::DARK_CAVE :
					   SoundSheets::SPRING_DAY;
	sounds.play_music(track);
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
		play_chest_sounds(old_chests);
	}
}

void SmessageHandler::check_new_day(uint32_t old_day, bool first)
{
	uint32_t day = world_state.get_game_time().day;
	if (!first && day != old_day) {
		world_state.sleep().start_day();
	}
}

void SmessageHandler::handle_world_snapshot(const ServerMsg &msg)
{
	const auto &snapshot = static_cast<const WorldSnapshot &>(msg);

	const bool first = !got_snapshot;
	const bool new_map = world_state.map().has_changed();
	got_snapshot = true;
	// Don't play an animal call right after connecting.
	if (first) {
		last_animal_call = std::chrono::steady_clock::now();
	}

	const std::vector<TilledTile> old_tilled =
		world_state.map().get_tilled_tiles();
	const std::vector<EnemyState> old_enemies =
		world_state.map().get_enemies();
	const std::vector<TrapState> old_traps = world_state.map().get_traps();
	const bool had_local = world_state.players().has_local();
	int old_x = 0;
	int old_y = 0;
	if (had_local) {
		old_x = world_state.players().get_local().get_x();
		old_y = world_state.players().get_local().get_y();
	}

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
		play_snapshot_sounds(old_tilled, old_enemies, old_traps,
				     had_local, old_x, old_y);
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
		play_stats_sounds(old_stats);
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
		play_community_sounds(old_sets);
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
	// The server sends the chest again after every move: only the first
	// one opens it.
	if (!world_state.chest().is_open()) {
		sounds.play_next("open_chest", SoundEvents::OPEN_CHEST);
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
	// La coordenada no se usa: el server ya sabe cuál es la cama.
	world_state.dialogs().ask_sleep(math::Coordinate{});
}

void SmessageHandler::handle_game_completed()
{
	world_state.dialogs().complete_game();
	sounds.play_next("stardrop", SoundEvents::STARDROP);
}

void SmessageHandler::play_stats_sounds(const Stats &before)
{
	const Stats &after = world_state.get_stats();
	if (after.health == 0 && before.health > 0) {
		sounds.play_next("death", SoundEvents::DEATH);
	} else if (after.health > before.health) {
		sounds.play_next("heal", SoundEvents::HEAL);
	}
	if (after.gold > before.gold) {
		sounds.play_next("coin", SoundEvents::COIN);
	}
}

void SmessageHandler::play_snapshot_sounds(
	const std::vector<TilledTile> &old_tilled,
	const std::vector<EnemyState> &old_enemies,
	const std::vector<TrapState> &old_traps, const bool had_local,
	const int old_x, const int old_y)
{
	play_crop_sounds(old_tilled);
	play_animal_sounds();
	play_enemy_sounds(old_enemies);
	play_trap_sounds(old_traps);
	play_step_sounds(had_local, old_x, old_y);
}

void SmessageHandler::play_crop_sounds(const std::vector<TilledTile> &old_tilled)
{
	for (const TilledTile &tile : world_state.map().get_tilled_tiles()) {
		auto previous = std::find_if(old_tilled.begin(),
					     old_tilled.end(),
					     [&tile](const TilledTile &old) {
						     return old.coordinate ==
							    tile.coordinate;
					     });
		bool was_tilled = previous != old_tilled.end();
		bool had_crop = was_tilled && !previous->crop_id.empty();
		if (was_tilled && !had_crop && !tile.crop_id.empty()) {
			sounds.play_next("harvest", SoundEvents::HARVEST);
		}
	}
}

std::string SmessageHandler::animal_species_to_play()
{
	const std::vector<AnimalState> &animals =
		world_state.map().get_animals();
	// Alternate species so chickens are not hidden behind the cows.
	const bool want_cow = next_animal_is_cow;
	next_animal_is_cow = !next_animal_is_cow;

	auto wanted = std::find_if(animals.begin(), animals.end(),
				   [want_cow](const AnimalState &animal) {
					   return (animal.species == "cow") ==
						  want_cow;
				   });
	if (wanted == animals.end()) {
		return animals.front().species;
	}
	return wanted->species;
}

void SmessageHandler::play_animal_call(const std::string &species)
{
	if (species == "cow") {
		sounds.play_next("cow", SoundEvents::COW);
	} else if (species == "chicken") {
		sounds.play_next("chicken", SoundEvents::CHICKEN);
	}
}

void SmessageHandler::play_animal_sounds()
{
	if (world_state.map().get_animals().empty()) {
		return;
	}

	// One call for the whole farm, spaced out to stay in the background.
	const auto now = std::chrono::steady_clock::now();
	if (now - last_animal_call < ANIMAL_GAP) {
		return;
	}
	last_animal_call = now;

	play_animal_call(animal_species_to_play());
}

bool SmessageHandler::previous_enemy_flags(
	const std::vector<EnemyState> &old_enemies, const EnemyState &enemy,
	bool &was_alive, bool &was_hurt, bool &was_moving) const
{
	auto previous = std::find_if(old_enemies.begin(), old_enemies.end(),
				     [&enemy](const EnemyState &old) {
					     return old.id == enemy.id;
				     });
	if (previous == old_enemies.end()) {
		return false;
	}
	was_alive = previous->alive;
	was_hurt = previous->hurt;
	was_moving = previous->moving;
	return true;
}

void SmessageHandler::play_enemy_death(const EnemyState &enemy)
{
	// Skeletons have their own death sound; the rest share one.
	if (enemy.kind == EnemyKind::Skeleton) {
		sounds.play_next("skeleton_die", SoundEvents::SKELETON_DIE);
	} else {
		sounds.play_next("monster_dead", SoundEvents::MONSTER_DEAD);
	}
}

void SmessageHandler::play_enemy_sounds(
	const std::vector<EnemyState> &old_enemies)
{
	for (const EnemyState &enemy : world_state.map().get_enemies()) {
		bool was_alive = false;
		bool was_hurt = false;
		bool was_moving = false;
		if (!previous_enemy_flags(old_enemies, enemy, was_alive,
					  was_hurt, was_moving)) {
			continue;
		}
		if (was_alive && !enemy.alive) {
			play_enemy_death(enemy);
		} else if (!was_hurt && enemy.hurt &&
			   enemy.kind == EnemyKind::Skeleton) {
			sounds.play_next("skeleton_hit",
					 SoundEvents::SKELETON_HIT);
		} else if (!was_moving && enemy.moving &&
			   enemy.kind == EnemyKind::Skeleton) {
			sounds.play_next("skeleton_step",
					 SoundEvents::SKELETON_STEP);
		}
	}
}

bool SmessageHandler::trap_just_activated(
	const TrapState &trap, const std::vector<TrapState> &old_traps) const
{
	auto previous = std::find_if(old_traps.begin(), old_traps.end(),
				     [&trap](const TrapState &old) {
					     return old.coordinate ==
							    trap.coordinate &&
						    old.type == trap.type;
				     });
	return previous != old_traps.end() && !previous->active;
}

void SmessageHandler::play_trap_sounds(const std::vector<TrapState> &old_traps)
{
	for (const TrapState &trap : world_state.map().get_traps()) {
		if (trap.type != TrapType::WallFlamethrower || !trap.active) {
			continue;
		}
		if (trap_just_activated(trap, old_traps)) {
			// Many traps can switch on at once: one sound is enough.
			sounds.play_next("fireball", SoundEvents::FIREBALL);
			break;
		}
	}
}

void SmessageHandler::play_step_for_terrain(MapState::Terrain terrain)
{
	if (terrain == MapState::Terrain::GRASS ||
	    terrain == MapState::Terrain::DIRT) {
		sounds.play_next("grassy_step", SoundEvents::GRASSY_STEP);
	} else if (terrain == MapState::Terrain::SAND) {
		sounds.play_next("sandy_step", SoundEvents::SANDY_STEP);
	} else if (terrain == MapState::Terrain::STONE) {
		sounds.play_next("stone_step", SoundEvents::STONE_STEP);
	} else if (terrain == MapState::Terrain::WOOD) {
		sounds.play_next("woody_step", SoundEvents::WOODY_STEP);
	}
}

void SmessageHandler::play_step_sounds(bool had_local, int old_x, int old_y)
{
	// Only the local player keeps a position across snapshots.
	if (!had_local || !world_state.players().has_local()) {
		return;
	}
	const Player &current = world_state.players().get_local();

	// Standing still is not a step, even if snapshots keep arriving.
	if (current.get_x() == old_x && current.get_y() == old_y) {
		return;
	}

	// Two snapshots can fall in the same step: space the sounds out.
	const auto now = std::chrono::steady_clock::now();
	if (now - last_step < STEP_GAP) {
		return;
	}
	last_step = now;

	// Positions are in world units; the map is indexed by tile.
	const math::Coordinate tile{ current.get_x() / UNITS_PER_TILE,
				     current.get_y() / UNITS_PER_TILE };
	play_step_for_terrain(world_state.map().terrain_at(tile));
}

void SmessageHandler::play_chest_sounds(
	const std::vector<DungeonChestState> &old_chests)
{
	for (const DungeonChestState &chest :
	     world_state.map().get_dungeon_chests()) {
		auto previous = std::find_if(
			old_chests.begin(), old_chests.end(),
			[&chest](const DungeonChestState &old) {
				return old.coordinate == chest.coordinate;
			});
		bool was_closed = previous != old_chests.end() &&
				  !previous->opened;
		if (was_closed && chest.opened) {
			sounds.play_next("open_chest", SoundEvents::OPEN_CHEST);
		}
	}
}

void SmessageHandler::play_community_sounds(
	const std::vector<CommunitySet> &old_sets)
{
	for (const CommunitySet &set : world_state.community().get_sets()) {
		auto previous = std::find_if(old_sets.begin(), old_sets.end(),
					     [&set](const CommunitySet &old) {
						     return old.id == set.id;
					     });
		bool was_incomplete = previous != old_sets.end() &&
				      !previous->completed;
		if (was_incomplete && set.completed) {
			sounds.play_next("quest_complete",
					 SoundEvents::QUEST_COMPLETE);
		}
	}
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
