//
// Created by avril on 28/10/26.
//

#include "inventory_handlers.h"

#include "common/protocol/client/message/msg_select_slot.h"
#include "common/protocol/client/message/msg_move_item.h"
#include "server/application/command/move_item_cmd.h"
#include "server/application/command/select_slot_cmd.h"
#include "server/application/command/use_item_cmd.h"

namespace infrastructure::game
{
void InventoryHandlers::handle_select_slot(
	application::inventory::InventoryService &inventory,
	const application::ClientRequest &request)
{
	const auto *select_slot =
		dynamic_cast<const Protocol::Client::Message::SelectSlot *>(
			request.msg.get());
	if (!select_slot) {
		return;
	}
	application::command::SelectSlotCommand command{
		inventory, request.player_id, select_slot->get_slot()
	};
	command.execute();
}

void InventoryHandlers::handle_move_item(
	application::inventory::InventoryService &inventory,
	const application::ClientRequest &request)
{
	const auto *move_item =
		dynamic_cast<const Protocol::Client::Message::MoveItem *>(
			request.msg.get());
	if (!move_item) {
		return;
	}
	application::command::MoveItemCommand command{ inventory,
						       request.player_id,
						       move_item->get_from(),
						       move_item->get_to() };
	command.execute();
}

void InventoryHandlers::handle_use_item(
	application::inventory::InventoryService &inventory,
	const application::ClientRequest &request)
{
	application::command::UseItemCommand command{ inventory,
						      request.player_id };
	command.execute();
}

void InventoryHandlers::register_handlers(
	CommandHandler &handler,
	application::inventory::InventoryService &inventory)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::SELECT_SLOT,
		[&inventory](const application::ClientRequest &request) {
			handle_select_slot(inventory, request);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::MOVE_ITEM,
		[&inventory](const application::ClientRequest &request) {
			handle_move_item(inventory, request);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::USE_ITEM,
		[&inventory](const application::ClientRequest &request) {
			handle_use_item(inventory, request);
		});
}
} // namespace infrastructure::game
