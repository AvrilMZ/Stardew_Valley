#include "container_handlers.h"

#include <memory>
#include <optional>
#include <vector>

#include "server/domain/inventory/inventory.h"
#include "common/protocol/server/message/msg_container_open.h"
#include "common/protocol/server/message/msg_container_close.h"
#include "common/protocol/client/message/msg_container_close.h"
#include "common/protocol/client/message/msg_container_move_item.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"

namespace
{
using Protocol::Client::Message::ContainerMoveItem;

application::chest::ChestSide
to_server_side(ContainerMoveItem::Side protocol_side)
{
	if (protocol_side == ContainerMoveItem::Side::INVENTORY) {
		return application::chest::ChestSide::Player;
	} else {
		return application::chest::ChestSide::Container;
	}
}
} // namespace

namespace infrastructure::game
{
void ContainerHandlers::notify_open(net::ClientsMonitor &monitor,
				    const core::PlayerId player_id,
				    const math::Coordinate &tile,
				    const domain::inventory::Inventory &contents)
{
	std::vector<Protocol::Server::Message::DTO::ItemSlot> slots;
	slots.reserve(contents.capacity());
	for (std::size_t i = 0; i < contents.capacity(); ++i) {
		const auto &slot = contents.at(i);
		slots.push_back(
			{ slot.id.value(), slot.quantity, slot.quality });
	}
	monitor.send_to(
		player_id,
		std::make_shared<Protocol::Server::Message::ContainerOpen>(
			tile, slots));
}

void ContainerHandlers::notify_close(net::ClientsMonitor &monitor,
				     const core::PlayerId player_id)
{
	monitor.send_to(
		player_id,
		std::make_shared<Protocol::Server::Message::ContainerClose>());
}

void ContainerHandlers::register_handlers(
	CommandHandler &handler, application::chest::CommonChestService &chests,
	net::ClientsMonitor &monitor)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::CONTAINER_CLOSE,
		[this, &chests,
		 &monitor](const application::ClientRequest &request) {
			const auto *msg = dynamic_cast<
				const Protocol::Client::Message::ContainerClose
					*>(request.msg.get());
			if (msg != nullptr) {
				handle_close(request.player_id, chests,
					     monitor);
			}
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CONTAINER_MOVE_ITEM,
		[this, &chests,
		 &monitor](const application::ClientRequest &request) {
			const auto *msg =
				dynamic_cast<const Protocol::Client::Message::
						     ContainerMoveItem *>(
					request.msg.get());
			if (msg != nullptr) {
				handle_move(request.player_id,
					    to_server_side(msg->from_side()),
					    msg->from_slot(),
					    to_server_side(msg->to_side()),
					    msg->to_slot(), msg->quantity(),
					    chests, monitor);
			}
		});
}

void ContainerHandlers::handle_close(
	const core::PlayerId player_id,
	application::chest::CommonChestService &chests,
	net::ClientsMonitor &monitor)
{
	const application::chest::ChestInteractionResult result =
		chests.close(player_id);
	if (result.closed) {
		notify_close(monitor, player_id);
	}
}

void ContainerHandlers::handle_move(
	const core::PlayerId player_id,
	const application::chest::ChestSide from_side,
	const std::uint8_t from_slot,
	const application::chest::ChestSide to_side, const std::uint8_t to_slot,
	const std::uint8_t quantity,
	application::chest::CommonChestService &chests,
	net::ClientsMonitor &monitor)
{
	const application::chest::ChestInteractionResult result = chests.move(
		player_id, from_side, from_slot, to_side, to_slot, quantity);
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
			notify_open(monitor, player_id,
				    chest->get_position().coordinate,
				    chest->get_inventory());
		}
	}
}
} // namespace infrastructure::game
