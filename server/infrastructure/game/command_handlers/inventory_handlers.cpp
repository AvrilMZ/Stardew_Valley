#include "inventory_handlers.h"

#include <memory>

#include "common/protocol/client/message/msg_select_slot.h"
#include "common/protocol/client/message/msg_move_item.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_player_action.h"
#include "server/application/command/move_item_cmd.h"
#include "server/application/command/select_slot_cmd.h"
#include "server/application/command/use_item_cmd.h"

namespace infrastructure::game
{
using application::ClientRequest;
using application::command::MoveItemCommand;
using application::command::SelectSlotCommand;
using application::command::UseItemCommand;
using application::decoration::DecorationService;
using application::enemy::CombatResult;
using application::enemy::CombatService;
using application::farming::FarmService;
using application::inventory::InventoryService;
using application::mining::MiningResult;
using application::mining::MiningService;

void InventoryHandlers::handle_select_slot(const ClientRequest &request,
					   InventoryService &inventory)
{
	const auto *select_slot =
		dynamic_cast<const Protocol::Client::Message::SelectSlot *>(
			request.msg.get());
	if (!select_slot) {
		return;
	}
	SelectSlotCommand command{ request.player_id, inventory,
				   select_slot->get_slot() };
	command.execute();
}

void InventoryHandlers::handle_move_item(const ClientRequest &request,
					 InventoryService &inventory)
{
	const auto *move_item =
		dynamic_cast<const Protocol::Client::Message::MoveItem *>(
			request.msg.get());
	if (!move_item) {
		return;
	}
	MoveItemCommand command{ request.player_id, inventory,
				 move_item->get_from(), move_item->get_to() };
	command.execute();
}

void InventoryHandlers::handle_use_item(const ClientRequest &request,
					net::ClientsMonitor &monitor,
					InventoryService &inventory,
					FarmService *farm,
					const MiningService *mining,
					CombatService *combat,
					DecorationService *decoration)
{
	const auto *use_item =
		dynamic_cast<const Protocol::Client::Message::TileAction *>(
			request.msg.get());

	if (use_item == nullptr) {
		return;
	}

	const math::Coordinate &clicked = use_item->get_coordinate();

	// Con la mano libre, se recoge la decoración clickeada.
	// `pick_up` ya exige que el slot seleccionado esté vacío.
	if (decoration != nullptr &&
	    decoration->pick_up(request.player_id, clicked).picked_up) {
		return;
	}

	if (decoration != nullptr &&
	    decoration->place_selected(request.player_id, clicked).placed) {
		return;
	}

	if (combat != nullptr) {
		const CombatResult result =
			combat->player_attack(request.player_id, clicked);
		if (result.handled) {
			return;
		}
	}

	if (mining != nullptr) {
		const MiningResult result =
			mining->use_selected_tool(request.player_id, clicked);
		if (result.handled) {
			if (result.orc_herd) {
				monitor.broadcast(std::make_shared<
						  Protocol::Server::Message::
							  ChatUpdate>(
					"Cavern",
					"A horde of orcs is approaching!"));
			}
			return;
		}
	}

	UseItemCommand command{ request.player_id, inventory, clicked, farm,
				decoration };
	command.execute();
}

void InventoryHandlers::notify_item_use(
	const ClientRequest &request, net::ClientsMonitor &monitor,
	application::player::PlayerManager *players)
{
	if (players == nullptr) {
		return;
	}
	const domain::player::Player *actor = players->find(request.player_id);
	if (actor == nullptr) {
		return;
	}
	const domain::inventory::InventorySlot *slot =
		actor->get_selected_item();
	if (slot == nullptr) {
		return;
	}

	const std::shared_ptr<Protocol::Server::Message::PlayerAction> action =
		std::make_shared<Protocol::Server::Message::PlayerAction>(
			actor->get_id().value(), slot->id.value());
	const core::MapId map_id = actor->get_position().map_id;
	for (const domain::player::Player *other : players->all()) {
		if (other->get_id() == actor->get_id() ||
		    other->get_position().map_id != map_id) {
			continue;
		}
		monitor.send_to(other->get_id(), action);
	}
}

void InventoryHandlers::register_handlers(
	CommandHandler &handler, net::ClientsMonitor &monitor,
	InventoryService &inventory, FarmService *farm,
	const MiningService *mining, CombatService *combat,
	DecorationService *decoration,
	application::player::PlayerManager *players)
{
	handler.register_handler(Protocol::Client::Message::Opcode::SELECT_SLOT,
				 [&inventory](const ClientRequest &request) {
					 handle_select_slot(request, inventory);
				 });

	handler.register_handler(Protocol::Client::Message::Opcode::MOVE_ITEM,
				 [&inventory](const ClientRequest &request) {
					 handle_move_item(request, inventory);
				 });

	handler.register_handler(
		Protocol::Client::Message::Opcode::USE_ITEM,
		[&inventory, &monitor, farm, mining, combat, decoration,
		 players](const ClientRequest &request) {
			notify_item_use(request, monitor, players);
			handle_use_item(request, monitor, inventory, farm,
					mining, combat, decoration);
		});
}
} // namespace infrastructure::game
