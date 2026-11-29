#include "game_loop.h"

#include <algorithm>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config.h"
#include "common/quality.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/dto/enemy_state_dto.h"
#include "common/protocol/server/message/dto/map_element_tile.h"
#include "common/protocol/server/message/dto/map_tile_dto.h"
#include "common/protocol/server/message/dto/player_character_dto.h"
#include "common/protocol/server/message/dto/player_state_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"
#include "common/protocol/server/message/msg_characters.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_dungeon_chests.h"
#include "common/protocol/server/message/msg_map_layout.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "server/application/client_request.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/animal/animal.h"
#include "server/domain/enemy/enemy.h"
#include "server/infrastructure/game/command_handlers/chat_handlers.h"
#include "server/infrastructure/game/command_handlers/cheats_handlers.h"
#include "server/infrastructure/game/command_handlers/community_center_handlers.h"
#include "server/infrastructure/game/command_handlers/day_handlers.h"
#include "server/infrastructure/game/command_handlers/interaction_handlers.h"
#include "server/infrastructure/game/command_handlers/inventory_handlers.h"
#include "server/infrastructure/game/command_handlers/market_handlers.h"
#include "server/infrastructure/game/command_handlers/match_handlers.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"

using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::DTO::PlayerState;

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
	, inventory_service_(players_, items, action_energy_cost)
	, decoration_service_(players_, items, world_)
	, common_chest_service_(world_, inventory_service_,
				config.player.interaction_radius)
	, farm_service_(players_, items, world_, &crops, config)
	, animal_service_(players_, world_, items, animals)
	, mining_service_(players_, items, world_, config)
	, community_center_service_(players_, items, community_sets, config)
	, enemy_service_(players_, world_, config)
	, combat_service_(players_, items, world_, enemy_service_, config)
	, dungeon_chest_service_(players_, world_, enemy_service_, config)
	, dungeon_service_(mining_service_, enemy_service_,
			   dungeon_chest_service_)
	, trap_service_(players_, world_, config)
	, market_service_(players_, items, config, vendors, &world_)
	, time_events_()
	, time_service_(domain::time::GameClock{ domain::time::GameTime{
							 initial_day },
						 game_minutes_per_real_second },
			time_events_)
	, day_service_(time_service_, time_events_, players_, world_, config)
	, restorer_(players_, usernames_, farm_service_, decoration_service_,
		    animal_service_, community_center_service_)
	, publisher_(monitor, time_service_, world_, players_, enemy_service_,
		     animal_service_, trap_service_, dungeon_chest_service_)
	, command_handler_()
{
	MatchHandlers::register_handlers(command_handler_, match_id_.value(),
					 monitor);
	MovementHandlers::register_handlers(command_handler_, players_);
	InventoryHandlers::register_handlers(command_handler_, monitor,
					     inventory_service_, &farm_service_,
					     &mining_service_, &combat_service_,
					     &decoration_service_);
	DayHandlers::register_handlers(command_handler_, day_service_);
	interaction_handlers_.register_handlers(
		command_handler_,
		InteractionServices{
			.day_service = day_service_,
			.world = world,
			.market = market_service_,
			.monitor = monitor,
			.farm = &farm_service_,
			.animals = &animal_service_,
			.chests = &dungeon_chest_service_,
			.common_chests = &common_chest_service_,
			.community = &community_center_service_,
			.inventory = &inventory_service_,
			.config = config,
		});
	container_handlers_.register_handlers(command_handler_,
					      common_chest_service_, monitor);
	MarketHandlers::register_handlers(command_handler_, market_service_,
					  monitor);
	CheatsHandlers::register_handlers(command_handler_, players_,
					  day_service_, world_,
					  community_center_service_,
					  animal_service_, monitor);
	ChatHandlers::register_handlers(command_handler_, players_, monitor);
	CommunityCenterHandlers::register_handlers(
		command_handler_, monitor, players_, community_center_service_);

	combat_service_.add_listener(community_center_service_);
	community_center_service_.set_market_bonus_receiver(&market_service_);
	community_center_service_.set_animal_service(&animal_service_);
	market_service_.set_animal_service(&animal_service_);
	time_events_.on_day_changed([this](const application::time::DayChanged
						   &event) {
		market_service_.set_day(event.new_day);
		dungeon_service_.advance_day();
		combat_service_.advance_day();
		const std::vector<application::farming::WateringNotice> notices =
			farm_service_.advance_day();
		if (!notices.empty()) {
			this->monitor.broadcast(
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Farm",
					std::to_string(notices.size()) +
						" crop(s) need watering."));
		}

		const std::vector<application::animal::AnimalDayNotice>
			animal_notices = animal_service_.advance_day();
		for (const application::animal::AnimalDayNotice &notice :
		     animal_notices) {
			std::ostringstream text;
			text << notice.ready_count << " "
			     << notice.animal_id.value() << "(s) have "
			     << notice.pending_count
			     << " product(s) ready to collect.";

			this->monitor.broadcast(
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Farm", text.str()));
		}

		// Se guarda el estado con el que arranca el día siguiente
		try {
			storage_.save(match_id_, match_name_, match_world_,
				      event.new_day, usernames_, world_,
				      animal_service_.animals(),
				      community_center_service_.statuses());
		} catch (const persistence::SaveError &e) {
			std::cerr << e.what() << std::endl;
		}
	});
}

void GameLoop::run()
{
	const std::chrono::duration<double> frame_duration =
		std::chrono::duration<double>(loop_.get_frame_duration());
	while (should_keep_running()) {
		process_requests();
		// Un cofre recogido o un jugador que se aleja cierra su popup.
		for (const auto &entry : common_chest_service_.prune_stale()) {
			ContainerHandlers::notify_close(monitor, entry.first);
		}
		refresh_collisions();
		const uint64_t elapsed_frames = loop_.sleep_until_next_frame();

		world_.update(frame_time_ *
			      static_cast<double>(elapsed_frames));
		animal_service_.update(frame_time_ *
				       static_cast<double>(elapsed_frames));
		enemy_service_.update(frame_time_ *
				      static_cast<double>(elapsed_frames));
		trap_service_.update(frame_time_ *
				     static_cast<double>(elapsed_frames));

		const std::vector<application::enemy::EnemyAttackEvent>
			attack_events = combat_service_.update(
				frame_time_ *
				static_cast<double>(elapsed_frames));
		for (const application::enemy::EnemyAttackEvent &event :
		     attack_events) {
			if (event.damage > 0) {
				community_center_service_.record_player_damage(
					event.player_id);
			}
		}

		observe_community_rooms();
		// El centro comunitario puede dar animales: se registran de inmediato
		// para que la colisión dinámica los detecte desde este mismo frame.
		refresh_collisions();

		// Incluir los ticks perdidos para que el reloj no se atrase si el
		// bucle tarda más que el intervalo objetivo de un frame.
		time_service_.update(frame_duration *
				     static_cast<double>(elapsed_frames));
		day_service_.update();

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

application::time::TimeEvents &GameLoop::get_time_events() noexcept
{
	return time_events_;
}

application::market::MarketService &GameLoop::get_market_service() noexcept
{
	return market_service_;
}

void GameLoop::spawn_initial_dungeon()
{
	dungeon_service_.spawn_initial();
	trap_service_.spawn_traps();
}

void GameLoop::refresh_collisions() const
{
	const std::vector<Player *> all_players = players_.all();
	std::vector<const domain::world::MovableEntity *> entities;
	entities.reserve(all_players.size() + enemy_service_.count() +
			 animal_service_.animals().size());
	for (const Player *player : all_players) {
		// cppcheck-suppress useStlAlgorithm
		entities.push_back(player);
	}

	for (const domain::enemy::Enemy *enemy : enemy_service_.all()) {
		if (enemy->is_alive()) {
			// cppcheck-suppress useStlAlgorithm
			entities.push_back(enemy);
		}
	}

	for (const domain::animal::Animal &animal : animal_service_.animals()) {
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
		case application::ClientRequest::Type::Connected: {
			Player &player = players_.add(
				core::PlayerId{ request.player_id },
				request.character.value());
			usernames_[request.player_id] = request.username;
			publisher_.on_player_joined(player);
			break;
		}
		case application::ClientRequest::Type::Disconnected: {
			// El nombre se lee antes de sacarlo de la partida.
			const Player *player = players_.find(request.player_id);
			const std::string name =
				player != nullptr ?
					std::string{ player->get_name() } :
					"A player";
			interaction_handlers_.cancel_offers_by(
				request.player_id, monitor);
			players_.remove(request.player_id);
			publisher_.on_player_left(
				core::PlayerId{ request.player_id }, name);
			break;
		}
		case application::ClientRequest::Type::Message:
			command_handler_.handle(request);
			break;
		}
	}
}

void GameLoop::observe_community_rooms()
{
	for (Player *player : players_.all()) {
		if (player == nullptr) {
			continue;
		}

		// Verifico si hay un 'Skull' en ese mapa.
		const domain::world::MapPosition position =
			player->get_position();
		bool has_skull = false;
		for (const domain::enemy::Enemy *enemy :
		     enemy_service_.in_map(position.map_id)) {
			if (enemy != nullptr && enemy->is_alive() &&
			    enemy->get_kind() ==
				    // cppcheck-suppress useStlAlgorithm
				    domain::enemy::EnemyKind::Skull) {
				has_skull = true;
				break;
			}
		}

		// Actualizo el estado del jugador en la habitacion.
		community_center_service_.observe_player_room(
			player->get_id(), position.map_id, has_skull,
			!player->is_unconscious());
	}
}

} // namespace infrastructure::game
