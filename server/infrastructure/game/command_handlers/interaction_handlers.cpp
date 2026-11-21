#include "interaction_handlers.h"

#include <memory>
#include <optional>
#include <sstream>

#include "common/protocol/client/message/msg_tile_action.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "server/application/animal/animal_service.h"
#include "server/domain/player/player.h"
#include "server/infrastructure/game/command_handlers/community_center_handlers.h"

const float INTERACTION_RADIUS = 3.5f; // TODO: mover constante al toml
const float CLICK_RADIUS = 2.0f; // TODO: mover constante al toml

namespace infrastructure::game
{
void InteractionHandlers::handle_interact(
	application::day::DayService &day_service, domain::world::World &world,
	application::market::MarketService &market,
	net::ClientsMonitor &monitor,
	const application::farming::FarmService *farm,
	application::animal::AnimalService *animals,
	application::dungeon::DungeonChestService *chests,
	const application::community::CommunityCenterService *community,
	const application::ClientRequest &request)
{
	const auto *interact =
		dynamic_cast<const Protocol::Client::Message::TileAction *>(
			request.msg.get());
	if (interact == nullptr) {
		return;
	}

	const domain::player::Player *player =
		world.find_player(request.player_id);
	if (!player) {
		return;
	}

	const math::Coordinate &clicked = interact->get_coordinate();

	if (try_sleep(day_service, world, request.player_id,
		      player->get_position(), clicked)) {
		return;
	}

	if (try_talk_to_merchant(request.player_id, player->get_position(),
				 clicked, market, monitor)) {
		return;
	}

	if (community != nullptr &&
	    try_use_community_center(request.player_id, world,
				     player->get_position(), clicked,
				     *community, monitor)) {
		return;
	}

	if (chests != nullptr) {
		const domain::decoration::DungeonChestOpenResult result =
			chests->open_at(request.player_id, clicked);
		if (result.handled) {
			return;
		}
	}

	if (farm != nullptr) {
		const std::optional<domain::farming::HarvestResult> harvested =
			farm->harvest_with_random_luck(request.player_id,
						       clicked);
		if (harvested) {
			return;
		}
	}

	if (animals != nullptr) {
		const domain::world::Map *map =
			world.find_map(player->get_position().map_id);
		if (map != nullptr && map->is_farm()) {
			const application::animal::MilkResult milked =
				animals->milk_ready(request.player_id);
			if (milked.pending_ready > 0) {
				monitor.send_to(
					request.player_id,
					std::make_shared<
						Protocol::Server::Message::
							ChatUpdate>(
						"Farm",
						"Your inventory is full. "
						"Make room to collect the "
						"milk."));
			}
		}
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
	       INTERACTION_RADIUS;
}

bool InteractionHandlers::try_sleep(
	application::day::DayService &day_service, domain::world::World &world,
	const core::PlayerId player_id,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate)
{
	const auto *bed = world.find_bed(player_id);
	if (bed == nullptr) {
		return false;
	}

	const domain::world::MapPosition &bed_position = bed->get_position();
	if (clicked_coordinate.distance_to(bed_position.coordinate) >
	    CLICK_RADIUS) {
		return false;
	}

	if (is_near(player_position, bed_position)) {
		(void)day_service.sleep(player_id);
	}

	return true;
}

bool InteractionHandlers::try_talk_to_merchant(
	const core::PlayerId player_id,
	const domain::world::MapPosition &player_position,
	const math::Coordinate &clicked_coordinate,
	application::market::MarketService &market,
	net::ClientsMonitor &monitor)
{
	for (const auto &vendor : market.vendors()) {
		const std::optional<domain::world::MapPosition> vendor_position =
			market.vendor_position(vendor.id);
		if (!vendor_position.has_value()) {
			continue;
		}

		if (clicked_coordinate.distance_to(
			    vendor_position->coordinate) > CLICK_RADIUS) {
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
	const application::community::CommunityCenterService &community,
	net::ClientsMonitor &monitor)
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

		const bool clicked_on_element =
			element.position.distance_to(clicked_coordinate) <=
			CLICK_RADIUS;
		if (!clicked_on_element) {
			continue;
		}

		const domain::world::MapPosition target{
			.map_id = player_position.map_id,
			.coordinate = element.position,
		};
		if (is_near(player_position, target)) {
			monitor.send_to(
				player_id,
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Community Center",
					community.status_text()));
			monitor.send_to(player_id,
					CommunityCenterHandlers::status_message(
						community));
		}
		return true;
	}

	return false;
}

void InteractionHandlers::register_handlers(
	CommandHandler &handler, application::day::DayService &day_service,
	domain::world::World &world, application::market::MarketService &market,
	net::ClientsMonitor &monitor, application::farming::FarmService *farm,
	application::animal::AnimalService *animals,
	application::dungeon::DungeonChestService *chests,
	application::community::CommunityCenterService *community)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::INTERACT,
		[&day_service, &world, &market, &monitor, farm, chests,
		 community,
		 animals](const application::ClientRequest &request) {
			handle_interact(day_service, world, market, monitor,
					farm, animals, chests, community,
					request);
		});
}

} // namespace infrastructure::game
