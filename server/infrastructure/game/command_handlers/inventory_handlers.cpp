//
// Created by avril on 28/10/26.
//

#include "inventory_handlers.h"

#include "server/application/command/use_item_cmd.h"

namespace infrastructure::game
{
void InventoryHandlers::handle_select_slot(
	application::inventory::InventoryService &inventory,
	const application::ClientRequest &request)
{
	// TODO: cuando SELECT_SLOT este en el protocolo.
	(void)inventory;
	(void)request;
}

void InventoryHandlers::handle_move_item(
	application::inventory::InventoryService &inventory,
	const application::ClientRequest &request)
{
	// TODO: cuando MOVE_ITEM este en el protocolo.
	(void)inventory;
	(void)request;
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
