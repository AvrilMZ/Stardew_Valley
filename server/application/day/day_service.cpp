#include "day_service.h"

#include <optional>
#include <utility>

namespace application::day
{
DayService::DayService(time::TimeService &time, time::TimeEvents &events,
		       player::PlayerManager &players,
		       domain::world::World &world,
		       const domain::config::GameConfig &config)
	: time_(time)
	, players_(players)
	, world_(world)
	, interaction_radius_(config.player.interaction_radius)
{
	events.on_day_ending(
		[this](const time::DayEnding &) { process_day_end(true); });
}

void DayService::update()
{
	// Caso que el día finaliza automáticamente
	if (all_players_unconscious()) {
		process_day_end(true);
		time_.sleep_until_next_day();
		return;
	}

	mark_unconscious_players_ready();
	// Caso que el día finaliza anticipadamente
	if (waiting_ && all_players_ready()) {
		finish_early_day();
	}
}

bool DayService::can_sleep(const core::PlayerId id) const
{
	auto *player = players_.find(id);
	if (player == nullptr || player->is_unconscious()) {
		return false;
	}

	auto *bed = world_.find_bed(id);
	if (bed == nullptr || bed->get_owner() != id) {
		return false;
	}

	const auto position = player->get_position();
	const auto bed_position = bed->get_position();
	if (position.map_id != bed_position.map_id) {
		return false;
	}

	// La distancia se mide desde el área de la cama, no desde su tile.
	float distance =
		position.coordinate.distance_to(bed_position.coordinate);
	const domain::world::Map *map = world_.find_map(bed_position.map_id);
	if (map != nullptr) {
		for (const domain::world::MapElement &element :
		     map->get_elements()) {
			if (element.type ==
				    domain::world::MapElementType::Bed &&
			    element.position == bed_position.coordinate) {
				distance = element.distance_to(
					position.coordinate);
				break;
			}
		}
	}
	return distance <= interaction_radius_;
}

bool DayService::sleep(const core::PlayerId id)
{
	if (!can_sleep(id)) {
		return false;
	}

	auto *player = players_.find(id);
	auto *bed = world_.find_bed(id);
	bed->sleep(*player);

	// En caso de que haya algo en la posicion de spawn.
	if (const std::optional<domain::world::MapPosition> respawn =
		    world_.get_respawn_position(id)) {
		player->set_position(*respawn);
	}

	waiting_ = true;

	// Si es el único conectado update() termina el día inmediatamente.
	ready_players_.insert(id);
	update();

	return true;
}

void DayService::on_day_end(DayEndHandler handler)
{
	day_end_handlers_.push_back(std::move(handler));
}

bool DayService::is_waiting_for_day() const noexcept
{
	return waiting_;
}

void DayService::skip_to_next_day()
{
	process_day_end(false, true);
	time_.sleep_until_next_day();
}

void DayService::process_day_end(const bool forced, const bool all_rested)
{
	if (forced) {
		// Quien no estaba durmiendo esperando a los demás se desmaya.
		for (auto *player : players_.all()) {
			if (!player->is_sleeping()) {
				player->collapse();
			}
		}
	}

	// Actualizo los eventos del final del dia (cultivos, animales, etc.)
	for (const auto &handler : day_end_handlers_) {
		handler();
	}

	for (auto *player : players_.all()) {
		// Me fijo si el jugador llegó a dormir. El cheat de avance de
		// día trata a todos como descansados para no dejarlos a medias.
		const bool rested = all_rested || player->is_sleeping();

		// Todos los jugadores reaparecen en su cama o, si no
		// tienen una, en un lugar libre de la cabaña.
		if (const std::optional<domain::world::MapPosition> respawn =
			    world_.get_respawn_position(player->get_id())) {
			player->set_position(*respawn);
		}
		player->wake_up(rested);
	}

	// Reinicio la votación para el dia siguiente
	ready_players_.clear();
	waiting_ = false;
}

void DayService::finish_early_day()
{
	process_day_end(false);
	time_.sleep_until_next_day();
}

bool DayService::all_players_ready() const
{
	for (const auto *player : players_.all()) {
		if (ready_players_.find(player->get_id()) ==
		    ready_players_.end()) {
			return false;
		}
	}
	return true;
}

bool DayService::all_players_unconscious() const
{
	const auto players = players_.all();
	if (players.empty()) {
		return false;
	}

	for (const auto *player : players) {
		if (!player->is_unconscious()) {
			return false;
		}
	}
	return true;
}

void DayService::mark_unconscious_players_ready()
{
	for (const auto *player : players_.all()) {
		if (player->is_unconscious()) {
			ready_players_.insert(player->get_id());
		}
	}
}
} // namespace application::day
