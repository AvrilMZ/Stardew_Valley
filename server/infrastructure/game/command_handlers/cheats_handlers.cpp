#include "cheats_handlers.h"

#include "common/protocol/client/message/cheats/msg_cheat_amount.h"
#include "common/protocol/client/message/cheats/msg_cheat_complete_bundle.h"
#include "common/protocol/server/message/msg_game_completed.h"
#include "server/application/command/cheats/add_gold.h"
#include "server/application/command/cheats/advance_day.h"
#include "server/application/command/cheats/advance_dungeon_level.h"
#include "server/application/command/cheats/care_all_animals.h"
#include "server/application/command/cheats/care_all_crops.h"
#include "server/application/command/cheats/complete_all_bundles.h"
#include "server/application/command/cheats/complete_bundle.h"
#include "server/application/command/cheats/heal_player.h"
#include "server/application/command/cheats/restore_energy.h"
#include "server/infrastructure/game/command_handlers/community_center_handlers.h"

namespace infrastructure::game
{
using Protocol::Client::Message::Cheats::CheatAmount;
using Protocol::Client::Message::Cheats::CompleteBundle;
using application::command::AddGoldCommand;
using application::community::CommunityCenterService;
using application::day::DayService;
using application::player::PlayerManager;
using domain::world::World;
using application::command::AdvanceDayCommand;
using application::command::AdvanceDungeonLevelCommand;
using application::command::CareAllCropsCommand;
using application::command::CareAllAnimalsCommand;
using application::command::CompleteAllBundlesCommand;
using application::command::CompleteBundleCommand;
using application::command::HealPlayerCommand;
using application::command::RestoreEnergyCommand;
using Protocol::Server::Message::GameCompleted;

namespace
{
/**
 * @brief Refresca el estado del centro comunitario en todos los clientes tras
 * un cheat de bundles y avisa si recién se completó la partida.
 */
void notify_community_state(const CommunityCenterService &community,
			    net::ClientsMonitor &monitor,
			    const bool was_completed)
{
	monitor.broadcast(CommunityCenterHandlers::status_message(community));
	if (!was_completed && community.all_claimed()) {
		monitor.broadcast(std::make_shared<GameCompleted>());
	}
}
} // namespace

void CheatsHandlers::handle_add_gold(const application::ClientRequest &request,
				     PlayerManager &players)
{
	const auto *cheat =
		dynamic_cast<const CheatAmount *>(request.msg.get());
	if (cheat == nullptr) {
		return;
	}
	AddGoldCommand command{ request.player_id, players,
				cheat->get_amount() };
	command.execute();
}

void CheatsHandlers::handle_heal_player(
	const application::ClientRequest &request, PlayerManager &players)
{
	HealPlayerCommand command{ request.player_id, players };
	command.execute();
}

void CheatsHandlers::handle_restore_energy(
	const application::ClientRequest &request, PlayerManager &players)
{
	RestoreEnergyCommand command{ request.player_id, players };
	command.execute();
}

void CheatsHandlers::handle_advance_day(
	const application::ClientRequest &request, DayService &day)
{
	(void)request;
	AdvanceDayCommand command{ day };
	command.execute();
}

void CheatsHandlers::handle_advance_dungeon_level(
	const application::ClientRequest &request, World &world)
{
	AdvanceDungeonLevelCommand command{ request.player_id, world };
	command.execute();
}

void CheatsHandlers::handle_care_all_crops(
	const application::ClientRequest &request, World &world)
{
	(void)request;
	CareAllCropsCommand command{ world };
	command.execute();
}

void CheatsHandlers::handle_care_all_animals(
	const application::ClientRequest &request,
	application::animal::AnimalService &animals)
{
	(void)request;
	CareAllAnimalsCommand command{ animals };
	command.execute();
}

void CheatsHandlers::handle_complete_bundle(
	const application::ClientRequest &request,
	CommunityCenterService &community, net::ClientsMonitor &monitor)
{
	const auto *cheat =
		dynamic_cast<const CompleteBundle *>(request.msg.get());
	if (cheat == nullptr) {
		return;
	}
	const bool was_completed = community.all_claimed();
	CompleteBundleCommand command{ community, cheat->get_bundle_id() };
	command.execute();
	notify_community_state(community, monitor, was_completed);
}

void CheatsHandlers::handle_complete_all_bundles(
	const application::ClientRequest &request,
	CommunityCenterService &community, net::ClientsMonitor &monitor)
{
	(void)request;
	const bool was_completed = community.all_claimed();
	CompleteAllBundlesCommand command{ community };
	command.execute();
	notify_community_state(community, monitor, was_completed);
}

void CheatsHandlers::register_handlers(
	CommandHandler &handler, PlayerManager &players, DayService &day,
	World &world, CommunityCenterService &community,
	application::animal::AnimalService &animals,
	net::ClientsMonitor &monitor)
{
	(void)animals;
	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_GOLD,
		[&players](const application::ClientRequest &request) {
			handle_add_gold(request, players);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_HEALTH,
		[&players](const application::ClientRequest &request) {
			handle_heal_player(request, players);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_ENERGY,
		[&players](const application::ClientRequest &request) {
			handle_restore_energy(request, players);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_ADVANCE_DAY,
		[&day](const application::ClientRequest &request) {
			handle_advance_day(request, day);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_NEXT_DUNGEON_LEVEL,
		[&world](const application::ClientRequest &request) {
			handle_advance_dungeon_level(request, world);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_CARE_ALL_CROPS,
		[&world](const application::ClientRequest &request) {
			handle_care_all_crops(request, world);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_CARE_ALL_ANIMALS,
		[&animals](const application::ClientRequest &request) {
			handle_care_all_animals(request, animals);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_COMPLETE_BUNDLE,
		[&community,
		 &monitor](const application::ClientRequest &request) {
			handle_complete_bundle(request, community, monitor);
		});

	handler.register_handler(
		Protocol::Client::Message::Opcode::CHEAT_COMPLETE_ALL_BUNDLES,
		[&community,
		 &monitor](const application::ClientRequest &request) {
			handle_complete_all_bundles(request, community,
						    monitor);
		});
}
} // namespace infrastructure::game
