#include "game_loop.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/quality.h"
#include "common/protocol/server/message/dto/player_state_dto.h"
#include "common/protocol/server/message/dto/item_slot_dto.h"
#include "common/protocol/server/message/msg_chat_update.h"
#include "common/protocol/server/message/msg_world_snapshot.h"
#include "common/protocol/server/message/msg_player_inventory.h"
#include "server/application/client_request.h"
#include "server/infrastructure/game/command_handlers/inventory_handlers.h"
#include "server/infrastructure/game/command_handlers/movement_handlers.h"

using Protocol::Server::Message::DTO::PlayerState;

namespace infrastructure::game
{
GameLoop::GameLoop(ClientsMonitor &monitor, domain::world::World &world,
		   application::ports::IPlayerManager &players,
		   const application::item::ItemRegistry &items,
		   const application::farming::CropRegistry &crops,
		   const double game_minutes_per_real_second,
		   const uint32_t tick_rate,
		   const domain::config::GameConfig *config)
	: monitor(monitor)
	, match_requests()
	, loop_(tick_rate)
	, frame_time_(1.0 / static_cast<double>(tick_rate))
	, world_(world)
	, players_(players)
	, inventory_service_(players_, items)
	, farm_service_(players_, items, world_, &crops, config)
	, time_events_()
	, time_service_(domain::time::GameClock{ domain::time::GameTime{},
						 game_minutes_per_real_second },
			time_events_)
	, command_handler_()
{
	MovementHandlers::register_handlers(command_handler_, players_);
	InventoryHandlers::register_handlers(
		command_handler_, inventory_service_, &farm_service_);
	time_events_.on_day_changed(
		[this](const application::time::DayChanged &) {
			const std::vector<application::farming::WateringNotice>
				notices = farm_service_.advance_day();
			if (notices.empty()) {
				return;
			}

			this->monitor.broadcast(
				std::make_shared<
					Protocol::Server::Message::ChatUpdate>(
					"Granja",
					"Hay " +
						std::to_string(notices.size()) +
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

		send_world_snapshot_to_all_players();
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
			send_inventory_update(player);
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

	std::vector<PlayerState> player_states;
	for (const domain::player::Player *player : players_.all()) {
		core::Direction serv_direction =
			player->get_movement().direction;
		PlayerState player_state{ player->get_id().value(),
					  player->get_position().coordinate,
					  static_cast<Direction>(
						  serv_direction),
					  player->get_movement().is_moving };
		player_states.push_back(player_state);
	}
	monitor.broadcast(std::make_shared<WorldSnapshot>(player_states));
}

void GameLoop::send_inventory_update(const Player &player) const
{
	using Inventory = domain::inventory::Inventory;
	using InventorySlot = domain::inventory::InventorySlot;
	using ItemSlot = Protocol::Server::Message::DTO::ItemSlot;
	using PlayerInventory = Protocol::Server::Message::PlayerInventory;

	size_t selected_slot = player.get_selected_slot();
	const Inventory &player_inv = player.get_inventory();
	std::vector<ItemSlot> inventory;
	for (size_t i = 0; i < player_inv.capacity(); i++) {
		const InventorySlot &slot = player_inv.at(i);
		inventory.push_back(ItemSlot{
			slot.id.value(), slot.quantity, slot.quality
		});
	}

	monitor.send_to(player.get_id(),
			std::make_shared<PlayerInventory>(
				static_cast<uint8_t>(selected_slot),
				inventory));
}

} // namespace infrastructure::game
