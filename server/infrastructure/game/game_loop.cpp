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

namespace
{
using Tile = domain::world::Tile;
using MapTile = Protocol::Server::Message::DTO::MapTile;
using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;

/**
 * @brief Crea un DTO de protocolo MapTile a partir de una Tile del
 * mapa del server.
 *
 * Sólo se envía el ID de la hoja y el recorte del sprite: el servidor no
 * conoce las rutas de las imágenes.
 *
 * @return DTO MapTile
 */
MapTile to_map_tile(const Tile &tile, const math::Coordinate &coord)
{
	return MapTile{ coord,
			static_cast<uint32_t>(tile.asset_id),
			static_cast<uint32_t>(tile.sprite_x),
			static_cast<uint32_t>(tile.sprite_y),
			static_cast<uint32_t>(tile.sprite_width),
			static_cast<uint32_t>(tile.sprite_height),
			std::string{} };
}

/**
 * @brief Crea el DTO de un elemento, incluyendo su caja física de interacción.
 */
MapElementTile to_map_element_tile(const domain::world::MapElement &element)
{
	const math::Coordinate size = element.footprint_tiles();
	const math::Coordinate offset = element.footprint_offset;
	return MapElementTile{
		.tile = to_map_tile(element.tile, element.position),
		.footprint_width = static_cast<uint32_t>(size.x),
		.footprint_height = static_cast<uint32_t>(size.y),
		.footprint_offset_x = static_cast<uint32_t>(offset.x),
		.footprint_offset_y = static_cast<uint32_t>(offset.y)
	};
}
} // namespace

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
		// cppcheck-suppress unassignedVariable
		for (const auto &[player_id, chest_id] :
		     common_chest_service_.prune_stale()) {
			(void)player_id;
			(void)chest_id;
			// ContainerHandlers::notify_close(monitor, player_id, chest_id);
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

		send_changed_map_layouts();
		send_world_snapshot_to_all_players();
		send_changed_inventories();
		send_changed_stats();
		send_changed_dungeon_chests();
	}
}

void GameLoop::restore_player(const persistence::SavedPlayer &saved)
{
	// No hay forma de crear un jugador desconectado: add() lo crea
	// (asignándole cabaña, cama y spawn) y remove() lo pasa a
	// desconectados hasta que retome la partida.
	usernames_[saved.id] = saved.username;
	Player &player = players_.add(saved.id, saved.character);
	player.set_gold(saved.gold);
	player.set_vitals(saved.vitals);
	domain::inventory::Inventory &inventory = player.get_inventory();
	restore_inventory(inventory, saved.inventory);
	players_.remove(saved.id);
}

void GameLoop::restore_tiles(const std::vector<persistence::SavedTile> &tiles)
{
	for (const persistence::SavedTile &tile : tiles) {
		farm_service_.restore_tilled(tile.map, tile.position);
		if (tile.crop.has_value()) {
			farm_service_.restore_crop(tile.map, tile.position,
						   tile.crop->id,
						   tile.crop->state);
		}
	}
}

void GameLoop::restore_inventory(
	domain::inventory::Inventory &inventory,
	const std::vector<persistence::SavedSlot> &slots)
{
	inventory.clear();
	for (const persistence::SavedSlot &slot : slots) {
		if (slot.slot < inventory.capacity()) {
			inventory.at(slot.slot) = slot.content;
		}
	}
}

void GameLoop::restore_decorations(
	const std::vector<persistence::SavedDecoration> &decorations)
{
	for (const persistence::SavedDecoration &decoration : decorations) {
		domain::inventory::Inventory *inventory =
			decoration_service_.restore(decoration.map,
						    decoration.position,
						    decoration.type);
		if (inventory != nullptr) {
			restore_inventory(*inventory, decoration.inventory);
		}
	}
}

void GameLoop::restore_animals(
	const std::vector<persistence::SavedAnimal> &animals)
{
	for (const persistence::SavedAnimal &animal : animals) {
		animal_service_.restore(animal.species, animal.state);
	}
}

void GameLoop::restore_community(const std::vector<persistence::SavedSet> &sets)
{
	for (const persistence::SavedSet &set : sets) {
		community_center_service_.restore(set.id, set.progress);
	}
}

void GameLoop::restore_world(const persistence::SavedMatch &saved)
{
	restore_tiles(saved.tiles);
	restore_decorations(saved.decorations);
	restore_animals(saved.animals);
	restore_community(saved.community_sets);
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
			monitor.send_to(player.get_id(),
					std::make_shared<Welcome>(
						player.get_id().value()));
			// Jugador nuevo o existente que retoma la partida
			// necesitan recibir stats e inventario.
			player.set_stats_changed(true);
			player.get_inventory().set_changed(true);
			send_map_to_new_player(player);
			send_characters_to_all_players();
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
			sent_maps_.erase(request.player_id);
			sent_map_revisions_.erase(request.player_id);
			monitor.broadcast_except(
				core::PlayerId{ request.player_id },
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Server", name + " has disconnected."));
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

void GameLoop::send_map_to_new_player(const Player &player)
{
	using MapLayout = Protocol::Server::Message::MapLayout;
	using MapElementTile = Protocol::Server::Message::DTO::MapElementTile;

	const core::MapId map_id = player.get_position().map_id;
	const domain::world::Map *map = world_.find_map(map_id);

	if (!map) {
		return;
	}

	// Map size
	uint32_t width = static_cast<uint32_t>(map->get_width());
	uint32_t height = static_cast<uint32_t>(map->get_height());

	std::vector<MapTile> tiles;
	std::vector<MapTile> overlays;
	tiles.reserve(static_cast<std::size_t>(width) *
		      static_cast<std::size_t>(height));

	// Tiles + Overlays
	for (uint32_t y = 0; y < height; y++) {
		for (uint32_t x = 0; x < width; x++) {
			// Tile
			math::Coordinate coordinate(x, y);
			const domain::world::Tile *tile =
				map->tile_at(coordinate);
			MapTile map_tile = to_map_tile(*tile, coordinate);
			tiles.push_back(map_tile);
			// Overlay
			const domain::world::Tile *overlay =
				map->get_overlay_at(coordinate);
			if (overlay) {
				MapTile overlay_map_tile =
					to_map_tile(*overlay, coordinate);
				overlays.push_back(overlay_map_tile);
			}
		}
	}
	// Elements
	std::vector<MapElementTile> elements;
	elements.reserve(map->get_elements().size() + map->placeable_count());
	for (const auto &element : map->get_elements()) {
		// Los portales no tienen representación visual
		if (element.type == domain::world::MapElementType::Portal) {
			continue;
		}
		elements.push_back(to_map_element_tile(element));
	}
	// Decoraciones colocadas después de cargar el mapa.
	// Envio unicamente el id del item y el cliente resuelve el resto
	for (const domain::decoration::Placeable *placeable :
	     map->get_all_placeables()) {
		const math::Coordinate coordinate =
			placeable->get_position().coordinate;
		if (map->has_element_at(coordinate)) {
			continue;
		}
		const core::ItemId item_id = placeable->get_type();
		if (item_id.value().empty()) {
			continue;
		}
		// Las decoraciones colocadas ocupan un tile (caja 1x1 por defecto).
		elements.push_back(MapElementTile{
			.tile = MapTile{ .coordinate = coordinate,
					 .asset_id = 0U,
					 .sprite_x = 0U,
					 .sprite_y = 0U,
					 .sprite_width = 0U,
					 .sprite_height = 0U,
					 .item_id = item_id.value() } });
	}
	// Creación y envío de mensaje
	monitor.send_to(player.get_id(),
			std::make_shared<MapLayout>(
				width, height, std::move(tiles),
				std::move(overlays), std::move(elements)));
	sent_maps_[player.get_id()] = map_id;
	sent_map_revisions_[player.get_id()] = map->get_layout_revision();
	send_dungeon_chests(player);
}

void GameLoop::send_changed_map_layouts()
{
	for (Player *player : players_.all()) {
		const core::MapId map_id = player->get_position().map_id;
		const domain::world::Map *map = world_.find_map(map_id);

		const auto map_it = sent_maps_.find(player->get_id());
		const auto revision_it =
			sent_map_revisions_.find(player->get_id());
		const bool map_changed = map_it == sent_maps_.end() ||
					 map_it->second != map_id;
		const bool layout_changed =
			map != nullptr &&
			(revision_it == sent_map_revisions_.end() ||
			 revision_it->second != map->get_layout_revision());
		if (map_changed || layout_changed) {
			send_map_to_new_player(*player);
		}
	}
}

void GameLoop::send_characters_to_all_players() const
{
	using Characters = Protocol::Server::Message::Characters;
	using PlayerCharacter = Protocol::Server::Message::DTO::PlayerCharacter;

	const std::vector<Player *> all_players = players_.all();
	std::vector<PlayerCharacter> characters;
	characters.reserve(all_players.size());
	for (const Player *player : all_players) {
		// cppcheck-suppress useStlAlgorithm
		characters.push_back(PlayerCharacter{
			player->get_id().value(), player->get_character() });
	}

	monitor.broadcast(std::make_shared<Characters>(characters));
}

void GameLoop::send_world_snapshot_to_all_players() const
{
	using WorldSnapshot = Protocol::Server::Message::WorldSnapshot;
	using GameTime = Protocol::Server::Message::DTO::GameTime;

	// La hora es común a todos los jugadores, indistintamente de su mapa.
	domain::time::GameTime sv_game_time = time_service_.now();
	GameTime game_time{ sv_game_time.day,
			    static_cast<uint8_t>(sv_game_time.hour),
			    static_cast<uint8_t>(sv_game_time.minute) };

	// Se envía un snapshot por mapa; los jugadores de un mapa reciben
	// sólo el estado del mapa en el que se encuentran al momento de
	// enviar el mensaje, ya que no necesitan conocer a otros jugadores
	// o elementos de otros mapas.
	const std::vector<domain::player::Player *> all_players =
		players_.all();
	for (const auto *map : world_.all_maps()) {
		// Armado de DTOs PlayerState de los jugadores del mapa actual.
		std::vector<PlayerState> player_states;
		std::vector<core::PlayerId> player_ids;
		player_states.reserve(all_players.size());
		player_ids.reserve(all_players.size());
		for (const domain::player::Player *player : all_players) {
			if (player->get_position().map_id != map->get_id()) {
				// Si el jugador no está en el mapa actual, no se
				// consideran sus datos ni se le envía este snapshot.
				continue;
			}
			core::Direction serv_dir =
				player->get_movement().direction;
			PlayerState player_state{
				player->get_id().value(), player->get_units(),
				core::DirectionUtils::to_protocol_direction(
					serv_dir),
				player->get_movement().is_moving
			};
			player_states.push_back(player_state);
			player_ids.push_back(player->get_id());
		}

		// Si no hay jugadores en el mapa, no hay a quién enviarle el snapshot.
		if (player_ids.empty()) {
			continue;
		}

		// Los DTOs se construyen sólo si hay jugadores a quien enviar el snapshot.
		std::vector<EnemyState> enemies = enemies_of(*map);
		std::vector<AnimalState> animals = animals_of(*map);
		std::vector<TilledTile> tilled_tiles = tilled_tiles_of(*map);
		std::vector<MineralTile> mineral_tiles = mineral_tiles_of(*map);
		std::vector<TrapState> traps = traps_of(*map);

		// Un único snapshot por mapa, compartido por todos sus jugadores.
		const std::shared_ptr<WorldSnapshot> snapshot =
			std::make_shared<WorldSnapshot>(
				game_time, std::move(player_states),
				std::move(enemies), std::move(animals),
				std::move(tilled_tiles),
				std::move(mineral_tiles), std::move(traps));

		for (const core::PlayerId &player_id : player_ids) {
			monitor.send_to(player_id, snapshot);
		}
	}
}

std::vector<GameLoop::TilledTile>
GameLoop::tilled_tiles_of(const domain::world::Map &map) const
{
	std::vector<GameLoop::TilledTile> tilled_tiles;
	for (const auto &position : map.tilled_positions()) {
		const auto *crop = map.crop_at(position);

		if (crop) {
			// Tile labrada y cultivada
			tilled_tiles.push_back(
				TilledTile{ position, crop->get_definition().id,
					    crop->stage(), crop->needs_water(),
					    crop->is_watered_today() });
		} else {
			// Tile labrada sin cultivo
			tilled_tiles.push_back(TilledTile{ position });
		}
	}
	return tilled_tiles;
}

std::vector<GameLoop::MineralTile>
GameLoop::mineral_tiles_of(const domain::world::Map &map) const
{
	std::vector<GameLoop::MineralTile> mineral_tiles;
	for (const auto &position : map.mineral_positions()) {
		const auto *mineral = map.mineral_at(position);
		if (!mineral) {
			continue;
		}
		mineral_tiles.push_back(
			MineralTile{ position, mineral->mineral_id.value() });
	}
	return mineral_tiles;
}

std::vector<GameLoop::TrapState>
GameLoop::traps_of(const domain::world::Map &map) const
{
	std::vector<GameLoop::TrapState> traps;
	traps.reserve(trap_service_.count());
	for (const application::dungeon::Trap &trap :
	     trap_service_.get_traps()) {
		if (trap.position.map_id == map.get_id()) {
			traps.push_back(TrapState{
				trap.position.coordinate, trap.type,
				trap.active,
				core::DirectionUtils::to_protocol_direction(
					trap.direction) });
		}
	}
	return traps;
}

std::vector<GameLoop::EnemyState>
GameLoop::enemies_of(const domain::world::Map &map) const
{
	std::vector<GameLoop::EnemyState> enemies;
	enemies.reserve(enemy_service_.count());
	for (const auto *enemy : enemy_service_.in_map(map.get_id())) {
		// cppcheck-suppress useStlAlgorithm
		enemies.push_back(EnemyState{
			enemy->get_id().value(), enemy->get_units(),
			core::DirectionUtils::to_protocol_direction(
				enemy->get_direction()),
			static_cast<uint32_t>(enemy->get_health()),
			static_cast<uint32_t>(enemy->get_max_health()),
			enemy->get_kind(), enemy->get_flame(),
			enemy->is_alive(), enemy->get_movement().is_moving,
			enemy->is_hurt(), enemy->is_attacking() });
	}
	return enemies;
}

std::vector<GameLoop::AnimalState>
GameLoop::animals_of(const domain::world::Map &map) const
{
	std::vector<GameLoop::AnimalState> animals;
	animals.reserve(animal_service_.animals().size());
	for (const auto *animal : animal_service_.in_map(map.get_id())) {
		// cppcheck-suppress useStlAlgorithm
		animals.push_back(AnimalState{
			animal->get_species().value(), animal->get_units(),
			core::DirectionUtils::to_protocol_direction(
				animal->get_direction()),
			animal->get_movement().is_moving,
			animal->is_ready_to_milk() });
	}
	return animals;
}

void GameLoop::send_inventory_update(Player &player)
{
	using Inventory = domain::inventory::Inventory;
	using InventorySlot = domain::inventory::InventorySlot;
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;
	using PlayerInventory = Protocol::Server::Message::PlayerInventory;

	Inventory &player_inv = player.get_inventory();
	std::vector<ItemSlot> inventory;
	inventory.reserve(player_inv.capacity());
	for (size_t i = 0; i < player_inv.capacity(); i++) {
		const InventorySlot &slot = player_inv.at(i);
		inventory.push_back(ItemSlot{ slot.id.value(), slot.quantity,
					      slot.quality });
	}

	player_inv.set_changed(false);
	monitor.send_to(
		player.get_id(),
		std::make_shared<PlayerInventory>(
			static_cast<uint8_t>(player.get_selected_slot()),
			inventory));
}

void GameLoop::send_changed_inventories()
{
	for (auto *player : players_.all()) {
		if (player->get_inventory().has_changed()) {
			send_inventory_update(*player);
		}
	}
}

void GameLoop::send_dungeon_chests(const Player &player) const
{
	using DungeonChests = Protocol::Server::Message::DungeonChests;

	std::vector<DungeonChestState> chests;
	const auto map_chests =
		dungeon_chest_service_.in_map(player.get_position().map_id);
	chests.reserve(map_chests.size());
	for (const auto *chest : map_chests) {
		// cppcheck-suppress useStlAlgorithm
		chests.push_back(DungeonChestState{ chest->position.coordinate,
						    chest->opened });
	}
	monitor.send_to(player.get_id(),
			std::make_shared<DungeonChests>(chests));
}

void GameLoop::send_changed_dungeon_chests()
{
	const auto &changed_maps =
		dungeon_chest_service_.maps_with_changed_chests();
	if (changed_maps.empty()) {
		return;
	}

	for (const Player *player : players_.all()) {
		if (changed_maps.contains(player->get_position().map_id)) {
			send_dungeon_chests(*player);
		}
	}
	dungeon_chest_service_.clear_changed_maps();
}

void GameLoop::send_player_stats_update(Player &player)
{
	using Stats = Protocol::Server::Message::DTO::Stats;
	using PlayerStats = Protocol::Server::Message::PlayerStats;

	Stats stats{
		static_cast<uint32_t>(player.get_gold()),
		static_cast<uint32_t>(player.get_health()),
		static_cast<uint32_t>(player.get_max_health()),
		static_cast<uint32_t>(player.get_energy()),
		static_cast<uint32_t>(player.get_max_energy()),
	};

	player.set_stats_changed(false);
	monitor.send_to(player.get_id(), std::make_shared<PlayerStats>(stats));
}

void GameLoop::send_changed_stats()
{
	for (auto *player : players_.all()) {
		if (player->stats_have_changed()) {
			send_player_stats_update(*player);
		}
	}
}

} // namespace infrastructure::game
