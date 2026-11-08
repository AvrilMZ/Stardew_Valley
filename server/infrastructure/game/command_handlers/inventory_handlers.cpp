//
// Created by avril on 28/10/26.
//

#include "inventory_handlers.h"

#include "server/application/command/use_item_cmd.h"

namespace infrastructure::game
{
void InventoryHandlers::handle_select_slot(
	const application::ClientRequest &request,
	application::inventory::InventoryService &inventory)
{
	// TODO: cuando SELECT_SLOT este en el protocolo.
	(void)inventory;
	(void)request;
}

void InventoryHandlers::handle_move_item(
	const application::ClientRequest &request,
	application::inventory::InventoryService &inventory)
{
	// TODO: cuando MOVE_ITEM este en el protocolo.
	(void)inventory;
	(void)request;
}

void InventoryHandlers::handle_use_item(
	const application::ClientRequest &request,
	application::inventory::InventoryService &inventory,
	application::farming::FarmService *farm)
{
	application::command::UseItemCommand command{
		request.player_id, inventory, farm
	};
	command.execute();
}

void InventoryHandlers::handle_interact(
	const application::ClientRequest &request,
	application::farming::FarmService *farm)
{
	if (farm != nullptr) {
		(void)farm->harvest(request.player_id);
	}
}

void InventoryHandlers::register_handlers(
	CommandHandler &handler,
	application::inventory::InventoryService &inventory,
	application::farming::FarmService *farm)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::SELECT_SLOT,
		[&inventory](const application::ClientRequest &request) {
			handle_select_slot(request, inventory);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::MOVE_ITEM,
		[&inventory](const application::ClientRequest &request) {
			handle_move_item(request, inventory);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::USE_ITEM,
		[&inventory, farm](const application::ClientRequest &request) {
			handle_use_item(request, inventory, farm);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::INTERACT,
		[farm](const application::ClientRequest &request) {
			handle_interact(request, farm);
		});
}
} // namespace infrastructure::game
