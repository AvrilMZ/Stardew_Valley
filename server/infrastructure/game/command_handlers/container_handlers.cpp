#include "container_handlers.h"

#include "server/domain/inventory/inventory.h"

namespace infrastructure::game
{
void ContainerHandlers::notify_open(const net::ClientsMonitor &monitor,
				    const core::PlayerId player_id,
				    const core::PlaceableId chest_id,
				    const domain::inventory::Inventory &contents)
{
	(void)monitor;
	(void)player_id;
	(void)chest_id;
	(void)contents;

	// std::vector<DTO::ContainerSlot> slots;
	// slots.reserve(contents.capacity());
	// for (std::size_t i = 0; i < contents.capacity(); ++i) {
	//     const auto &slot = contents.at(i);
	//     slots.push_back({ slot.id.value(), slot.quantity, slot.quality });
	// }
	// monitor.send_to(
	//     player_id,
	//     std::make_shared<Protocol::Server::Message::ContainerOpen>(
	//         chest_id.value(), slots));
}

void ContainerHandlers::notify_close(const net::ClientsMonitor &monitor,
				     const core::PlayerId player_id,
				     const core::PlaceableId chest_id)
{
	(void)monitor;
	(void)player_id;
	(void)chest_id;

	// monitor.send_to(
	//     player_id,
	//     std::make_shared<Protocol::Server::Message::ContainerClose>(
	//         chest_id.value()));
}

void ContainerHandlers::register_handlers(
	const CommandHandler &handler,
	const application::chest::CommonChestService &chests,
	const net::ClientsMonitor &monitor)
{
	(void)handler;
	(void)chests;
	(void)monitor;

	// handler.register_handler(
	//     Protocol::Client::Message::Opcode::CLOSE_CONTAINER,
	//     [&chests, &monitor](const application::ClientRequest &request) {
	//         const auto *msg = dynamic_cast<const CloseContainer *>(
	//             request.msg.get());
	//         if (msg != nullptr) {
	//             handle_close(request.player_id, msg->get_chest_id(), chests,
	//                          monitor);
	//         }
	//     });
	//
	// handler.register_handler(
	//     Protocol::Client::Message::Opcode::MOVE_CONTAINER_ITEM,
	//     [&chests, &monitor](const application::ClientRequest &request) {
	//         const auto *msg = dynamic_cast<const MoveContainerItem *>(
	//             request.msg.get());
	//         if (msg != nullptr) {
	//             handle_move(request.player_id, msg->get_from_side(),
	//                         msg->get_from_slot(), msg->get_to_side(),
	//                         msg->get_to_slot(), msg->get_quantity(), chests,
	//                         monitor);
	//         }
	//     });
}

void ContainerHandlers::handle_close(
	const core::PlayerId player_id, const core::PlaceableId chest_id,
	application::chest::CommonChestService &chests,
	const net::ClientsMonitor &monitor)
{
	const application::chest::ChestInteractionResult result =
		chests.close(player_id, chest_id);
	if (result.closed) {
		notify_close(monitor, player_id, result.placeable_id);
	}
}

void ContainerHandlers::handle_move(
	const core::PlayerId player_id, const std::uint8_t from_side,
	const std::uint8_t from_slot, const std::uint8_t to_side,
	const std::uint8_t to_slot, const std::uint8_t quantity,
	application::chest::CommonChestService &chests,
	const net::ClientsMonitor &monitor)
{
	const application::chest::ChestInteractionResult result = chests.move(
		player_id,
		static_cast<application::chest::ChestSide>(from_side),
		from_slot, static_cast<application::chest::ChestSide>(to_side),
		to_slot, quantity);
	if (!result.handled) {
		return;
	}

	// Tras cualquier movimiento se reenvía el snapshot completo para que el
	// popup nunca quede desincronizado.
	const std::optional<core::PlaceableId> open_id =
		chests.open_chest(player_id);
	if (open_id.has_value()) {
		const domain::decoration::Chest *chest = chests.chest(*open_id);
		if (chest != nullptr) {
			notify_open(monitor, player_id, chest->get_id(),
				    chest->get_inventory());
		}
	}
}
} // namespace infrastructure::game
