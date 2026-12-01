#include "interaction_handlers.h"

#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "common/protocol/client/message/msg_gift_response.h"
#include "common/protocol/client/message/msg_tile_action.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_gift_offer.h"
#include "common/protocol/server/message/msg_gift_cancelled.h"
#include "common/protocol/server/message/msg_community_status_open.h"
#include "common/protocol/server/message/msg_sleep_confirm.h"
#include "server/application/animal/animal_service.h"
#include "server/domain/player/player.h"
#include "server/infrastructure/game/command_handlers/community_center_handlers.h"
#include "server/infrastructure/game/command_handlers/container_handlers.h"

namespace infrastructure::game
{
using application::ClientRequest;
using application::animal::AnimalService;
using application::animal::MilkResult;
using application::chest::ChestInteractionResult;
using application::chest::CommonChestService;
using application::community::CommunityCenterService;
using application::day::DayService;
using application::dungeon::DungeonChestService;
using application::farming::FarmService;
using application::gift::GiftService;
using application::inventory::InventoryService;
using application::market::MarketService;

void InteractionHandlers::handle_interact(const InteractionServices &services,
					  const ClientRequest &request)
{
	const auto *interact =
		dynamic_cast<const Protocol::Client::Message::TileAction *>(
			request.msg.get());
	if (interact == nullptr) {
		return;
	}

	const domain::player::Player *player =
		services.world.find_player(request.player_id);
	if (!player) {
		return;
	}

	const math::Coordinate &clicked = interact->get_coordinate();

	if (services.inventory != nullptr &&
	    try_gift(request.player_id, services.world, services.inventory,
		     services.monitor, player->get_position(), clicked)) {
		return;
	}

	if (try_sleep(services.day_service, services.world, request.player_id,
		      player->get_position(), clicked, services.monitor)) {
		return;
	}

	if (try_talk_to_merchant(request.player_id, player->get_position(),
				 clicked, services.market, services.monitor)) {
		return;
	}

	if (services.community != nullptr &&
	    try_use_community_center(request.player_id, services.world,
				     player->get_position(), clicked,
				     *services.community, services.monitor)) {
		return;
	}

	if (services.chests != nullptr) {
		if (try_open_chest(*services.chests, request.player_id,
				   clicked)) {
			return;
		}
	}

	if (services.common_chests != nullptr &&
	    try_use_common_chest(*services.common_chests, services.monitor,
				 request.player_id, clicked)) {
		return;
	}

	if (services.farm != nullptr) {
		if (try_harvest(*services.farm, request.player_id, clicked)) {
			return;
		}
	}

	if (services.animals != nullptr) {
		try_milk(services.world, *services.animals, services.monitor,
			 request.player_id, player->get_position(), clicked);
	}
}

bool InteractionHandlers::try_open_chest(
	DungeonChestService &chests, const core::PlayerId player_id,
	const math::Coordinate &clicked_coordinate)
{
	return chests.open_at(player_id, clicked_coordinate).handled;
}

bool InteractionHandlers::try_use_common_chest(
	CommonChestService &chests, net::ClientsMonitor &monitor,
	const core::PlayerId player_id,
	const math::Coordinate &clicked_coordinate)
{
	const ChestInteractionResult result =
		chests.toggle(player_id, clicked_coordinate);
	if (result.opened) {
		const domain::decoration::Chest *chest =
			chests.chest(result.placeable_id);
		if (chest != nullptr) {
			ContainerHandlers::notify_open(
				monitor, player_id,
				chest->get_position().coordinate,
				chest->get_inventory());
		}
	} else if (result.closed) {
		ContainerHandlers::notify_close(monitor, player_id);
	}
	return result.handled;
}

bool InteractionHandlers::try_harvest(const FarmService &farm,
				      const core::PlayerId player_id,
				      const math::Coordinate &clicked_coordinate)
{
	return farm.harvest_with_random_luck(player_id, clicked_coordinate)
		.has_value();
}

void InteractionHandlers::try_milk(
	domain::world::World &world, AnimalService &animals,
	net::ClientsMonitor &monitor, const core::PlayerId player_id,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate)
{
	const domain::world::Map *map = world.find_map(player_position.map_id);
	domain::player::Player *player = world.find_player(player_id);
	if (map == nullptr || !map->is_farm() || player == nullptr) {
		return;
	}

	// El clic debe caer sobre el animal y el jugador debe estar al alcance.
	const domain::world::MapPosition target{
		.map_id = player_position.map_id,
		.coordinate = clicked_coordinate
	};
	if (!is_near(player_position, target)) {
		return;
	}

	const MilkResult milked = animals.milk_at(player_position.map_id,
						  clicked_coordinate, *player);
	if (milked.pending_ready > 0) {
		monitor.send_to(
			player_id,
			std::make_shared<Protocol::Server::Message::ChatUpdate>(
				"Farm",
				"Your inventory is full. Make room to collect the "
				"animal products."));
	}
}

bool InteractionHandlers::is_near(
	const domain::world::MapPosition &player_position,
	const domain::world::MapPosition &target_position)
{
	if (player_position.map_id != target_position.map_id) {
		return false;
	}

	const math::Coordinate player_coordinate = player_position.coordinate;
	const math::Coordinate target_coordinate = target_position.coordinate;

	return player_coordinate.distance_to(target_coordinate) <=
	       interaction_radius_;
}

bool InteractionHandlers::try_sleep(
	DayService &day_service, domain::world::World &world,
	const core::PlayerId player_id,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate,
	net::ClientsMonitor &monitor)
{
	const auto *bed = world.find_bed(player_id);
	if (bed == nullptr) {
		return false;
	}

	const domain::world::MapPosition &bed_position = bed->get_position();
	bool clicked_bed = clicked_coordinate == bed_position.coordinate;
	const domain::world::Map *map = world.find_map(bed_position.map_id);
	if (map != nullptr) {
		clicked_bed = clicked_bed ||
			      map->bed_area_distance(bed_position.coordinate,
						     clicked_coordinate) ==
				      0.0f;
	}

	// Caso de que el jugador este tapando la cama.
	const bool clicked_player = clicked_coordinate ==
				    player_position.coordinate;
	if (bed_position.map_id != player_position.map_id ||
	    (!clicked_bed && !clicked_player)) {
		return false;
	}

	if (day_service.can_sleep(player_id)) {
		monitor.send_to(
			player_id,
			std::make_shared<
				Protocol::Server::Message::SleepConfirm>());
	}

	return true;
}

bool InteractionHandlers::try_talk_to_merchant(
	const core::PlayerId player_id,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate, MarketService &market,
	net::ClientsMonitor &monitor)
{
	for (const auto &vendor : market.vendors()) {
		const std::optional<domain::world::MapPosition> vendor_position =
			market.vendor_position(vendor.id);
		if (!vendor_position.has_value()) {
			continue;
		}

		if (vendor_position->map_id != player_position.map_id ||
		    clicked_coordinate != vendor_position->coordinate) {
			continue;
		}

		if (is_near(player_position, *vendor_position)) {
			if (market.talking_to(player_id) == vendor.id) {
				// Ya hablaba con el npc: no saluda nuevamente
				return true;
			}
			if (!market.start_talking(player_id, vendor.id)) {
				return true;
			}
			std::ostringstream text;
			text << "Hi! These are the commands I know:"
			     << "\n/catalog"
			     << "\n/buy <item> <amount>"
			     << "\n/sell <item> <amount> [quality]";
			monitor.send_to(
				player_id,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					vendor.name, text.str()));
		}
		return true;
	}
	return false;
}

bool InteractionHandlers::try_use_community_center(
	const core::PlayerId player_id, domain::world::World &world,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate,
	const CommunityCenterService &community, net::ClientsMonitor &monitor)
{
	const domain::world::Map *map = world.find_map(player_position.map_id);
	if (map == nullptr) {
		return false;
	}

	for (const domain::world::MapElement &element : map->get_elements()) {
		if (element.type !=
		    domain::world::MapElementType::CommunityCenter) {
			continue;
		}

		if (element.position != clicked_coordinate) {
			continue;
		}

		// El alcance se mide desde cualquier tile de la hitbox.
		if (element.distance_to(player_position.coordinate) <=
		    interaction_radius_) {
			monitor.send_to(
				player_id,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Community Center",
					"Welcome to the Community Center!"));
			monitor.send_to(player_id,
					CommunityCenterHandlers::status_message(
						community));
			monitor.send_to(
				player_id,
				std::make_shared<Protocol::Server::Message::
							 CommunityStatusOpen>());
		}
		return true;
	}

	return false;
}

bool InteractionHandlers::try_gift(
	const core::PlayerId player_id, domain::world::World &world,
	InventoryService *inventory, net::ClientsMonitor &monitor,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate)
{
	if (inventory == nullptr) {
		return false;
	}

	const domain::player::Player *giver = world.find_player(player_id);
	if (giver == nullptr) {
		return false;
	}

	for (const domain::player::Player *target :
	     world.all_connected_players()) {
		if (target == nullptr || target->get_id() == player_id) {
			continue;
		}
		if (target->get_position().map_id != player_position.map_id) {
			continue;
		}
		if (clicked_coordinate != target->get_position().coordinate) {
			continue;
		}
		if (!is_near(player_position, target->get_position())) {
			continue;
		}

		const domain::inventory::InventorySlot *selected =
			giver->get_selected_item();
		if (selected == nullptr || selected->empty()) {
			return true;
		}

		if (selected->quantity == 0 ||
		    !inventory->is_giftable(selected->id)) {
			monitor.send_to(
				player_id,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Gift", "That item cannot be gifted."));
			return true;
		}

		const core::GiftId offer_id = gift_service_.create_offer(
			player_id, target->get_id(), giver->get_selected_slot(),
			selected->id);

		monitor.send_to(
			target->get_id(),
			std::make_shared<Protocol::Server::Message::GiftOffer>(
				offer_id.value(),
				std::string(giver->get_name()),
				selected->id.value()));

		return true;
	}

	return false;
}

void InteractionHandlers::handle_gift_response(
	const Protocol::Client::Message::GiftResponse &response,
	InventoryService *inventory, net::ClientsMonitor &monitor,
	domain::world::World &world)
{
	const auto offer_opt = gift_service_.take_offer(
		core::GiftId{ response.get_offer_id() });
	if (!offer_opt.has_value()) {
		return;
	}
	const GiftService::Offer offer = offer_opt.value();

	const domain::player::Player *giver = world.find_player(offer.giver);
	const domain::player::Player *target = world.find_player(offer.target);

	if (!response.is_accepted()) {
		if (giver != nullptr) {
			std::ostringstream text;
			text << (target != nullptr ? target->get_name() :
						     "The player")
			     << " rejected your gift.";
			monitor.send_to(
				offer.giver,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Gift", text.str()));
		}
		return;
	}

	if (inventory == nullptr) {
		return;
	}

	const std::uint16_t transferred = inventory->transfer_item(
		offer.giver, offer.target, offer.slot, 1);
	if (transferred > 0) {
		if (giver != nullptr) {
			std::ostringstream text;
			text << "You gifted " << transferred << " "
			     << offer.item.value() << " to "
			     << (target != nullptr ? target->get_name() :
						     "the player")
			     << ".";
			monitor.send_to(
				offer.giver,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Gift", text.str()));
		}
		if (target != nullptr) {
			std::ostringstream received;
			received << (giver != nullptr ? giver->get_name() :
							"Someone")
				 << " gifted you " << transferred << " "
				 << offer.item.value() << ".";
			monitor.send_to(
				offer.target,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Gift", received.str()));
		}
	} else {
		if (giver != nullptr) {
			monitor.send_to(
				offer.giver,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Gift", "That item cannot be gifted."));
		}
	}
}

void InteractionHandlers::cancel_offers_by(core::PlayerId player_id,
					   net::ClientsMonitor &monitor)
{
	const std::vector<core::PlayerId> notified =
		gift_service_.cancel_by_player(player_id);
	for (core::PlayerId target_id : notified) {
		monitor.send_to(
			target_id,
			std::make_shared<
				Protocol::Server::Message::GiftCancelled>());
	}
}

void InteractionHandlers::register_handlers(CommandHandler &handler,
					    const InteractionServices &services)
{
	interaction_radius_ = services.config.player.interaction_radius;

	handler.register_handler(Protocol::Client::Message::Opcode::INTERACT,
				 [this,
				  services](const ClientRequest &request) {
					 handle_interact(services, request);
				 });

	handler.register_handler(
		Protocol::Client::Message::Opcode::GIFT_RESPONSE,
		[this, services](const ClientRequest &request) {
			const auto *response = dynamic_cast<
				const Protocol::Client::Message::GiftResponse *>(
				request.msg.get());
			if (response == nullptr) {
				return;
			}
			handle_gift_response(*response, services.inventory,
					     services.monitor, services.world);
		});
}

} // namespace infrastructure::game
