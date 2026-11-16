#include "interaction_handlers.h"

#include <memory>
#include <optional>
#include <sstream>

#include "common/protocol/client/message/msg_interact.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "server/domain/player/player.h"

const float INTERACTION_RADIUS = 3.5f; // TODO: mover constante al toml
const float CLICK_RADIUS = 1.0f; // TODO: mover constante al toml
const float BED_CLICK_RADIUS = 4.0f;

namespace infrastructure::game
{
void InteractionHandlers::handle_interact(
	application::day::DayService &day_service, domain::world::World &world,
	application::market::MarketService &market,
	infrastructure::net::ClientsMonitor &monitor,
	const application::farming::FarmService *farm,
	const application::mining::MiningService *mining,
	application::dungeon::DungeonChestService *chests,
	application::enemy::CombatService *combat,
	const application::ClientRequest &request)
{
	const auto *interact =
		dynamic_cast<const Protocol::Client::Message::Interact *>(
			request.msg.get());
	if (interact == nullptr) {
		return;
	}

	domain::player::Player *player = world.find_player(request.player_id);
	if (!player) {
		return;
	}

	if (try_sleep(day_service, world, request.player_id,
		      player->get_position(), interact->get_coordinate())) {
		return;
	}

	if (try_talk_to_merchant(request.player_id, player->get_position(),
				 interact->get_coordinate(), market, monitor)) {
		return;
	}

	const math::Coordinate &clicked = interact->get_coordinate();

	if (chests != nullptr) {
		const domain::decoration::DungeonChestOpenResult result =
			chests->open_at(request.player_id, clicked);
		if (result.handled) {
			return;
		}
	}

	if (combat != nullptr) {
		const application::enemy::CombatResult result =
			combat->player_attack(request.player_id, clicked);
		if (result.handled) {
			return;
		}
	}

	if (mining != nullptr) {
		const application::mining::MiningResult result =
			mining->use_selected_tool(request.player_id, clicked);
		if (result.handled) {
			if (result.orc_herd) {
				monitor.broadcast(std::make_shared<
						  Protocol::Server::Message::
							  ChatUpdate>(
					"Caverna",
					"¡Una manada de orcos se aproxima!"));
			}
			return;
		}
	}

	if (farm != nullptr) {
		if (farm->use_selected_tool(request.player_id, clicked).handled) {
			return;
		}
		(void)farm->water(request.player_id, clicked);
		(void)farm->harvest(request.player_id, clicked);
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
	    BED_CLICK_RADIUS) {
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
	infrastructure::net::ClientsMonitor &monitor)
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
			if (!market.start_talking(player_id, vendor.id)) {
				return true;
			}
			std::ostringstream text;
			text << "¡Hola! Estos son los comandos que reconozco:"
			     << "\n/consultar_catalogo"
			     << "\n/comprar <ítem> <cantidad>"
			     << "\n/vender <ítem> <cantidad> [calidad]";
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

void InteractionHandlers::register_handlers(
	CommandHandler &handler, application::day::DayService &day_service,
	domain::world::World &world, application::market::MarketService &market,
	infrastructure::net::ClientsMonitor &monitor,
	application::farming::FarmService *farm,
	application::mining::MiningService *mining,
	application::dungeon::DungeonChestService *chests,
	application::enemy::CombatService *combat)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::INTERACT,
		[&day_service, &world, &market, &monitor, farm, mining, chests,
		 combat](const application::ClientRequest &request) {
			handle_interact(day_service, world, market, monitor,
					farm, mining, chests, combat, request);
		});
}

} // namespace infrastructure::game
