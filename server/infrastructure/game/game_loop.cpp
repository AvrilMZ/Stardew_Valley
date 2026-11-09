#include "game_loop.h"

#include <memory>
#include <string>
#include <vector>

#include "common/quality.h"
#include "common/protocol/server/message/dto/game_time_dto.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/dto/player_state_dto.h"
#include "common/protocol/server/message/dto/player_stats_dto.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_welcome.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "common/protocol/server/message/msg_player_stats.h"
#include "server/application/client_request.h"
#include "server/infrastructure/game/command_handlers/day_handlers.h"
#include "server/infrastructure/game/command_handlers/interaction_handlers.h"
#include "server/infrastructure/game/command_handlers/inventory_handlers.h"
#include "server/infrastructure/game/command_handlers/match_handlers.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"

using Protocol::Server::Message::Welcome;
using Protocol::Server::Message::DTO::PlayerState;

namespace
{

Direction to_protocol_direction(const core::Direction direction)
{
	switch (direction) {
	case core::Direction::North:
		return UP;
	case core::Direction::South:
		return DOWN;
	case core::Direction::West:
		return LEFT;
	case core::Direction::East:
		return RIGHT;
	}
	return DOWN;
}

} // namespace

namespace infrastructure::game
{
GameLoop::GameLoop(const core::MatchId &match_id,
		   infrastructure::net::ClientsMonitor &monitor,
		   domain::world::World &world,
		   application::ports::IPlayerManager &players,
		   const application::item::ItemRegistry &items,
		   const application::farming::CropRegistry &crops,
		   const double game_minutes_per_real_second,
		   const uint32_t tick_rate, const int action_energy_cost,
		   const domain::config::GameConfig *config)
	: match_id_(match_id)
	, monitor(monitor)
	, match_requests()
	, loop_(tick_rate)
	, frame_time_(1.0 / static_cast<double>(tick_rate))
	, world_(world)
	, players_(players)
	, inventory_service_(players_, items, action_energy_cost)
	, farm_service_(players_, items, world_, &crops, config)
	, time_events_()
	, time_service_(domain::time::GameClock{ domain::time::GameTime{},
						 game_minutes_per_real_second },
			time_events_)
	, day_service_(time_service_, time_events_, players_, world_)
	, command_handler_()
{
	MatchHandlers::register_handlers(command_handler_, match_id_.value(),
					 monitor);
	MovementHandlers::register_handlers(command_handler_, players_);
	InventoryHandlers::register_handlers(
		command_handler_, inventory_service_, &farm_service_);
	DayHandlers::register_handlers(command_handler_, day_service_);
	InteractionHandlers::register_handlers(command_handler_, day_service_,
					       world, &farm_service_);
	time_events_.on_day_changed([this](const application::time::DayChanged
						   &) {
		const std::vector<application::farming::WateringNotice> notices =
			farm_service_.advance_day();
		if (notices.empty()) {
			return;
		}

		this->monitor.broadcast(
			std::make_shared<Protocol::Server::Message::ChatUpdate>(
				"Granja",
				"Hay " + std::to_string(notices.size()) +
					" cultivo(s) que necesitan riego."));
	});
}

void GameLoop::run()
{
	const std::chrono::duration<double> frame_duration =
		std::chrono::duration<double>(loop_.get_frame_duration());
	while (should_keep_running()) {
		process_requests();
		const uint64_t elapsed_frames = loop_.sleep_until_next_frame();

		world_.update(frame_time_ *
			      static_cast<double>(elapsed_frames));
		// Incluir los ticks perdidos para que el reloj no se atrase si el
		// bucle tarda más que el intervalo objetivo de un frame.
		time_service_.update(frame_duration *
				     static_cast<double>(elapsed_frames));
		day_service_.update();

		send_world_snapshot_to_all_players();
		send_changed_inventories();
		send_changed_stats();
	}
}

Queue<application::ClientRequest> &GameLoop::get_requests_queue()
{
	return match_requests;
}

application::time::TimeEvents &GameLoop::time_events() noexcept
{
	return time_events_;
}

void GameLoop::process_requests()
{
	application::ClientRequest request;
	while (match_requests.try_pop(request)) {
		switch (request.type) {
		case application::ClientRequest::Type::Connected: {
			const Player &player = players_.add(
				core::PlayerId{ request.player_id },
				"pepe"); // FIXME: cambiar nombre
			monitor.send_to(player.get_id(),
					std::make_shared<Welcome>(
						player.get_id().value()));
			break;
		}
		case application::ClientRequest::Type::Disconnected:
			players_.remove(request.player_id);
			break;
		case application::ClientRequest::Type::Message:
			command_handler_.handle(request);
			break;
		}
	}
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
	for (const auto *map : world_.all_maps()) {
		// Armado de DTOs PlayerState de los jugadores del mapa actual.
		std::vector<PlayerState> player_states;
		std::vector<core::PlayerId> player_ids;
		for (const domain::player::Player *player : players_.all()) {
			if (player->get_position().map_id != map->get_id()) {
				// Si el jugador no está en el mapa actual, no se
				// consideran sus datos ni se le envía este snapshot.
				continue;
			}
			core::Direction serv_dir =
				player->get_movement().direction;
			PlayerState player_state{
				player->get_id().value(), player->get_units(),
				to_protocol_direction(serv_dir),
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
		std::vector<TilledTile> tilled_tiles = tilled_tiles_of(*map);

		// Un único snapshot por mapa, compartido por todos sus jugadores.
		const std::shared_ptr<WorldSnapshot> snapshot =
			std::make_shared<WorldSnapshot>(
				game_time, player_states, tilled_tiles);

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
			tilled_tiles.push_back(TilledTile{
				position, crop->get_definition().id,
				crop->stage(), crop->needs_water() });
		} else {
			// Tile labrada sin cultivo
			tilled_tiles.push_back(TilledTile{ position });
		}
	}
	return tilled_tiles;
}

void GameLoop::send_inventory_update(Player &player)
{
	using Inventory = domain::inventory::Inventory;
	using InventorySlot = domain::inventory::InventorySlot;
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;
	using PlayerInventory = Protocol::Server::Message::PlayerInventory;

	Inventory &player_inv = player.get_inventory();
	std::vector<ItemSlot> inventory;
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
