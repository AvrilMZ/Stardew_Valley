#include "game_state_publisher.h"

#include <memory>
#include <utility>
#include <vector>

#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/player_state_dto.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_welcome.h"

namespace infrastructure::game
{
GameStatePublisher::GameStatePublisher(
	net::ClientsMonitor &monitor,
	const application::time::TimeService &time,
	const domain::world::World &world,
	application::player::PlayerManager &players,
	const application::enemy::EnemyService &enemies,
	const application::animal::AnimalService &animals,
	const application::dungeon::TrapService &traps,
	application::dungeon::DungeonChestService &dungeon_chests)
	: monitor_(monitor)
	, time_(time)
	, world_(world)
	, players_(players)
	, dungeon_chests_(dungeon_chests)
	, world_builder_(traps, enemies, animals)
	, map_builder_(dungeon_chests)
	, player_builder_(players)
{
}

void GameStatePublisher::on_player_joined(Player &player)
{
	monitor_.send_to(player.get_id(),
			 std::make_shared<Protocol::Server::Message::Welcome>(
				 player.get_id().value()));
	// Jugador nuevo o existente que retoma la partida necesitan recibir
	// stats e inventario.
	player.set_stats_changed(true);
	player.get_inventory().set_changed(true);
	send_map_to_new_player(player);
	send_characters_to_all_players();
}

void GameStatePublisher::on_player_left(core::PlayerId player_id,
					const std::string &name)
{
	sent_maps_.erase(player_id);
	sent_map_revisions_.erase(player_id);
	monitor_.broadcast_except(
		player_id,
		std::make_shared<Protocol::Server::Message::ChatUpdate>(
			"Server", name + " has disconnected."));
}

void GameStatePublisher::publish_changes()
{
	send_changed_map_layouts();
	send_world_snapshot_to_all_players();
	send_changed_inventories();
	send_changed_stats();
	send_changed_dungeon_chests();
	send_player_locations();
}

void GameStatePublisher::send_map_to_new_player(const Player &player)
{
	const core::MapId map_id = player.get_position().map_id;
	const domain::world::Map *map = world_.find_map(map_id);
	if (!map) {
		return;
	}
	monitor_.send_to(player.get_id(), map_builder_.layout_of(*map));
	sent_maps_[player.get_id()] = map_id;
	sent_map_revisions_[player.get_id()] = map->get_layout_revision();
	send_dungeon_chests(player);
}

void GameStatePublisher::send_changed_map_layouts()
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

void GameStatePublisher::send_characters_to_all_players() const
{
	monitor_.broadcast(player_builder_.characters());
}

void GameStatePublisher::send_world_snapshot_to_all_players() const
{
	using WorldSnapshot = Protocol::Server::Message::WorldSnapshot;
	using GameTime = Protocol::Server::Message::DTO::GameTime;
	using PlayerState = Protocol::Server::Message::DTO::PlayerState;

	// La hora es común a todos los jugadores, indistintamente de su mapa.
	const domain::time::GameTime sv_game_time = time_.now();
	const GameTime game_time{ sv_game_time.day,
				  static_cast<uint8_t>(sv_game_time.hour),
				  static_cast<uint8_t>(sv_game_time.minute) };

	// Se envía un snapshot por mapa; los jugadores de un mapa reciben
	// sólo el estado del mapa en el que se encuentran al momento de
	// enviar el mensaje, ya que no necesitan conocer a otros jugadores
	// o elementos de otros mapas.
	const std::vector<Player *> all_players = players_.all();
	for (const auto *map : world_.all_maps()) {
		// Armado de DTOs PlayerState de los jugadores del mapa actual.
		std::vector<PlayerState> player_states;
		std::vector<core::PlayerId> player_ids;
		player_states.reserve(all_players.size());
		player_ids.reserve(all_players.size());
		for (const Player *player : all_players) {
			if (player->get_position().map_id != map->get_id()) {
				// Si el jugador no está en el mapa actual, no se
				// consideran sus datos ni se le envía este snapshot.
				continue;
			}
			const core::Direction serv_dir =
				player->get_movement().direction;
			player_states.push_back(PlayerState{
				player->get_id().value(), player->get_units(),
				core::DirectionUtils::to_protocol_direction(
					serv_dir),
				player->get_movement().is_moving });
			player_ids.push_back(player->get_id());
		}

		// Si no hay jugadores en el mapa, no hay a quién enviarle el
		// snapshot.
		if (player_ids.empty()) {
			continue;
		}

		// Un único snapshot por mapa, compartido por todos sus jugadores.
		// Los DTOs se construyen sólo si hay a quién enviarlo.
		const std::shared_ptr<WorldSnapshot> snapshot =
			std::make_shared<WorldSnapshot>(
				game_time, std::move(player_states),
				world_builder_.enemies_of(*map),
				world_builder_.animals_of(*map),
				world_builder_.tilled_tiles_of(*map),
				world_builder_.mineral_tiles_of(*map),
				world_builder_.traps_of(*map));

		for (const core::PlayerId &player_id : player_ids) {
			monitor_.send_to(player_id, snapshot);
		}
	}
}

void GameStatePublisher::send_inventory_update(Player &player)
{
	player.get_inventory().set_changed(false);
	monitor_.send_to(player.get_id(), player_builder_.inventory_of(player));
}

void GameStatePublisher::send_changed_inventories()
{
	for (Player *player : players_.all()) {
		if (player->get_inventory().has_changed()) {
			send_inventory_update(*player);
		}
	}
}

void GameStatePublisher::send_player_stats_update(Player &player)
{
	player.set_stats_changed(false);
	monitor_.send_to(player.get_id(), player_builder_.stats_of(player));
}

void GameStatePublisher::send_changed_stats()
{
	for (Player *player : players_.all()) {
		if (player->stats_have_changed()) {
			send_player_stats_update(*player);
		}
	}
}

void GameStatePublisher::send_dungeon_chests(const Player &player) const
{
	monitor_.send_to(
		player.get_id(),
		map_builder_.dungeon_chests_of(player.get_position().map_id));
}

void GameStatePublisher::send_changed_dungeon_chests()
{
	const auto &changed_maps = dungeon_chests_.maps_with_changed_chests();
	if (changed_maps.empty()) {
		return;
	}

	for (const Player *player : players_.all()) {
		if (changed_maps.contains(player->get_position().map_id)) {
			send_dungeon_chests(*player);
		}
	}
	dungeon_chests_.clear_changed_maps();
}

void GameStatePublisher::send_player_locations() const
{
	std::vector<const Player *> watching;
	for (const Player *player : players_.all()) {
		if (player->is_map_open()) {
			// cppcheck-suppress useStlAlgorithm
			watching.push_back(player);
		}
	}
	if (watching.empty()) {
		return;
	}
	const std::shared_ptr<Protocol::Server::Message::PlayerLocations>
		locations = player_builder_.locations();
	for (const Player *player : watching) {
		monitor_.send_to(player->get_id(), locations);
	}
}
} // namespace infrastructure::game
