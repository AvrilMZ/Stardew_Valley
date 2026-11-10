#include "interaction_handlers.h"
#include "common/protocol/client/message/msg_interact.h"

const float INTERACTION_RADIUS = 2.0f; // TODO: mover constante al toml
const float CLICK_RADIUS = 1.0f; // TODO: mover constante al toml

namespace infrastructure::game
{
void InteractionHandlers::handle_interact(
	application::day::DayService &day_service, domain::world::World &world,
	application::farming::FarmService *farm,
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

	// La cosecha reutiliza INTERACT; se atiende en este único handler para
	// no pisar el registro del opcode con el de la cama.
	if (farm != nullptr) {
		(void)farm->harvest(request.player_id);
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

void InteractionHandlers::register_handlers(
	CommandHandler &handler, application::day::DayService &day_service,
	domain::world::World &world, application::farming::FarmService *farm)
{
	handler.register_handler(
		Protocol::Client::Message::Opcode::INTERACT,
		[&day_service, &world,
		 farm](const application::ClientRequest &request) {
			handle_interact(day_service, world, farm, request);
		});
}
} // namespace infrastructure::game
