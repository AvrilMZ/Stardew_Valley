#include "game_loop.h"

#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "common/protocol/server/message/msg_chat_update.h"
#include "server/domain/animal/animal.h"
#include "server/domain/enemy/enemy.h"
#include "server/infrastructure/game/command_handlers/container_handlers.h"

namespace infrastructure::game
{
GameLoop::GameLoop(
	const std::string &saves_dir, const core::MatchId &match_id,
	const std::string &match_name, const std::string &match_world,
	net::ClientsMonitor &monitor, domain::world::World &world,
	std::uint32_t initial_day, application::player::PlayerManager &players,
	const application::item::ItemRegistry &items,
	const application::farming::CropRegistry &crops,
	const application::animal::AnimalRegistry &animals,
	const std::vector<domain::community::CommunitySet> &community_sets,
	const std::vector<domain::market::Vendor> &vendors,
	const double game_minutes_per_real_second, const uint32_t tick_rate,
	const int action_energy_cost, const domain::config::GameConfig &config)
	: storage_(saves_dir)
	, match_id_(match_id)
	, match_name_(match_name)
	, match_world_(match_world)
	, monitor(monitor)
	, match_requests()
	, loop_(tick_rate)
	, frame_time_(1.0 / static_cast<double>(tick_rate))
	, world_(world)
	, players_(players)
	, services_(players_, world_,
		    GameServicesSetup{
			    .items = items,
			    .crops = crops,
			    .animals = animals,
			    .community_sets = community_sets,
			    .vendors = vendors,
			    .initial_day = initial_day,
			    .game_minutes_per_real_second =
				    game_minutes_per_real_second,
			    .action_energy_cost = action_energy_cost,
			    .config = config,
		    })
	, handlers_(services_, monitor, players_, world_, match_id_, config)
	, restorer_(players_, usernames_, services_.farm, services_.decorations,
		    services_.animals, services_.community)
	, publisher_(monitor, services_.time, world_, players_,
		     services_.enemies, services_.animals, services_.traps,
		     services_.dungeon_chests)
{
	services_.time_events.on_day_changed(
		[this](const application::time::DayChanged &event) {
			on_day_changed(event);
		});
}

void GameLoop::run()
{
	const std::chrono::duration<double> frame_duration =
		std::chrono::duration<double>(loop_.get_frame_duration());
	while (should_keep_running()) {
		process_requests();
		// Un cofre recogido o un jugador que se aleja cierra su popup.
		for (const auto &entry :
		     services_.common_chests.prune_stale()) {
			ContainerHandlers::notify_close(monitor, entry.first);
		}
		// Al empezar un día nuevo se borran los enemigos, y eso pasa al final
		// del tick, después del refresh de abajo. Sin este, el mundo usaría
		// punteros a enemigos borrados.
		refresh_collisions();
		const uint64_t elapsed_frames = loop_.sleep_until_next_frame();
		const std::chrono::duration<double> delta =
			frame_time_ * static_cast<double>(elapsed_frames);

		world_.update(delta);
		services_.animals.update(delta);
		services_.enemies.update(delta);
		services_.traps.update(delta);

		const std::vector<application::enemy::EnemyAttackEvent>
			attack_events = services_.combat.update(delta);
		for (const application::enemy::EnemyAttackEvent &event :
		     attack_events) {
			if (event.damage > 0) {
				services_.community.record_player_damage(
					event.player_id);
			}
		}

		observe_community_rooms();
		// El centro comunitario puede dar animales: se registran de inmediato
		// para que la colisión dinámica los detecte desde este mismo frame.
		refresh_collisions();

		// Incluir los ticks perdidos para que el reloj no se atrase si el
		// bucle tarda más que el intervalo objetivo de un frame.
		services_.time.update(frame_duration *
				      static_cast<double>(elapsed_frames));
		services_.day.update();

		publisher_.publish_changes();
	}
}

void GameLoop::restore_player(const persistence::SavedPlayer &saved)
{
	restorer_.restore_player(saved);
}

void GameLoop::restore_world(const persistence::SavedMatch &saved)
{
	restorer_.restore_world(saved);
}

Queue<application::ClientRequest> &GameLoop::get_requests_queue()
{
	return match_requests;
}

void GameLoop::spawn_initial_dungeon()
{
	services_.dungeon.spawn_initial();
	services_.traps.spawn_traps();
}

void GameLoop::on_day_changed(const application::time::DayChanged &event)
{
	using ChatUpdate = Protocol::Server::Message::ChatUpdate;

	services_.market.set_day(event.new_day);
	services_.dungeon.advance_day();
	services_.combat.advance_day();

	const std::vector<application::farming::WateringNotice> notices =
		services_.farm.advance_day();
	if (!notices.empty()) {
		monitor.broadcast(std::make_shared<ChatUpdate>(
			"Farm", std::to_string(notices.size()) +
					" crop(s) need watering."));
	}
	const std::vector<application::animal::AnimalDayNotice> animal_notices =
		services_.animals.advance_day();
	for (const application::animal::AnimalDayNotice &notice :
	     animal_notices) {
		std::ostringstream text;
		text << notice.ready_count << " " << notice.animal_id.value()
		     << "(s) have " << notice.pending_count
		     << " product(s) ready to collect.";
		monitor.broadcast(
			std::make_shared<ChatUpdate>("Farm", text.str()));
	}
	// Se guarda el estado con el que arranca el día siguiente
	try {
		storage_.save(match_id_, match_name_, match_world_,
			      event.new_day, usernames_, world_,
			      services_.animals.animals(),
			      services_.community.statuses());
	} catch (const persistence::SaveError &e) {
		std::cerr << e.what() << std::endl;
	}
}

void GameLoop::refresh_collisions() const
{
	const std::vector<Player *> all_players = players_.all();
	std::vector<const domain::world::MovableEntity *> entities;
	entities.reserve(all_players.size() + services_.enemies.count() +
			 services_.animals.animals().size());
	for (const Player *player : all_players) {
		// cppcheck-suppress useStlAlgorithm
		entities.push_back(player);
	}
	for (const domain::enemy::Enemy *enemy : services_.enemies.all()) {
		if (enemy->is_alive()) {
			// cppcheck-suppress useStlAlgorithm
			entities.push_back(enemy);
		}
	}
	for (const domain::animal::Animal &animal :
	     services_.animals.animals()) {
		// cppcheck-suppress useStlAlgorithm
		entities.push_back(&animal);
	}

	world_.set_collision_entities(std::move(entities));
}

void GameLoop::process_requests()
{
	application::ClientRequest request;
	while (match_requests.try_pop(request)) {
		switch (request.type) {
		case application::ClientRequest::Type::Connected:
			on_player_connected(request);
			break;
		case application::ClientRequest::Type::Disconnected:
			on_player_disconnected(request);
			break;
		case application::ClientRequest::Type::Message:
			handlers_.handle(request);
			break;
		}
		// Un pedido puede agregar o sacar entidades colisionables
		// (vender animales, recompensas del centro).
		refresh_collisions();
	}
}

void GameLoop::on_player_connected(const application::ClientRequest &request)
{
	Player &player = players_.add(core::PlayerId{ request.player_id },
				      request.character.value());
	usernames_[request.player_id] = request.username;
	publisher_.on_player_joined(player);
}

void GameLoop::on_player_disconnected(const application::ClientRequest &request)
{
	// El nombre se lee antes de sacarlo de la partida.
	const Player *player = players_.find(request.player_id);
	const std::string name = player != nullptr ?
					 std::string{ player->get_name() } :
					 "A player";
	handlers_.cancel_offers_by(request.player_id, monitor);
	players_.remove(request.player_id);
	publisher_.on_player_left(core::PlayerId{ request.player_id }, name);
}

void GameLoop::observe_community_rooms()
{
	for (const Player *player : players_.all()) {
		if (player == nullptr) {
			continue;
		}
		// Verifico si hay un 'Skull' en ese mapa.
		const domain::world::MapPosition position =
			player->get_position();
		bool has_skull = false;
		for (const domain::enemy::Enemy *enemy :
		     services_.enemies.in_map(position.map_id)) {
			if (enemy != nullptr && enemy->is_alive() &&
			    enemy->get_kind() ==
				    // cppcheck-suppress useStlAlgorithm
				    domain::enemy::EnemyKind::Skull) {
				has_skull = true;
				break;
			}
		}
		// Actualizo el estado del jugador en la habitacion.
		services_.community.observe_player_room(
			player->get_id(), position.map_id, has_skull,
			!player->is_unconscious());
	}
}
} // namespace infrastructure::game
