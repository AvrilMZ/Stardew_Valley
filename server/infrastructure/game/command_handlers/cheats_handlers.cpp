#include "cheats_handlers.h"

#include "server/application/command/cheats/add_gold.h"
#include "server/application/command/cheats/advance_day.h"
#include "server/application/command/cheats/advance_dungeon_level.h"
#include "server/application/command/cheats/care_all_crops.h"
#include "server/application/command/cheats/complete_all_bundles.h"
#include "server/application/command/cheats/complete_bundle.h"
#include "server/application/command/cheats/heal_player.h"
#include "server/application/command/cheats/restore_energy.h"

namespace infrastructure::game
{
using application::command::AddGoldCommand;
using application::community::CommunityCenterService;
using application::day::DayService;
using application::ports::IPlayerManager;
using domain::world::World;
using application::command::AdvanceDayCommand;
using application::command::AdvanceDungeonLevelCommand;
using application::command::CareAllCropsCommand;
using application::command::CompleteAllBundlesCommand;
using application::command::CompleteBundleCommand;
using application::command::HealPlayerCommand;
using application::command::RestoreEnergyCommand;

void CheatsHandlers::handle_add_gold(const application::ClientRequest &request,
				     IPlayerManager &players,
				     const std::int32_t amount)
{
	AddGoldCommand command{ request.player_id, players, amount };
	command.execute();
}

void CheatsHandlers::handle_heal_player(
	const application::ClientRequest &request, IPlayerManager &players)
{
	HealPlayerCommand command{ request.player_id, players };
	command.execute();
}

void CheatsHandlers::handle_restore_energy(
	const application::ClientRequest &request, IPlayerManager &players)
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

void CheatsHandlers::handle_complete_bundle(
	const application::ClientRequest &request,
	CommunityCenterService &community, const std::string &bundle_id)
{
	(void)request;
	CompleteBundleCommand command{ community, bundle_id };
	command.execute();
}

void CheatsHandlers::handle_complete_all_bundles(
	const application::ClientRequest &request,
	CommunityCenterService &community)
{
	(void)request;
	CompleteAllBundlesCommand command{ community };
	command.execute();
}

void CheatsHandlers::register_handlers(const CommandHandler &handler,
				       const IPlayerManager &players,
				       const DayService &day,
				       const World &world,
				       const CommunityCenterService &community)
{
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::ADD_GOLD,
	// 	[&players](const application::ClientRequest &request) {
	// 		handle_add_gold(request, players);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::HEAL_PLAYER,
	// 	[&players](const application::ClientRequest &request) {
	// 		handle_heal_player(request, players);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::RESTORE_ENERGY,
	// 	[&players](const application::ClientRequest &request) {
	// 		handle_restore_energy(request, players);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::ADVANCE_DAY,
	// 	[&day](const application::ClientRequest &request) {
	// 		handle_advance_day(request, day);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::ADVANCE_DUNGEON_LEVEL,
	// 	[&world](const application::ClientRequest &request) {
	// 		handle_advance_dungeon_level(request, world);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::CARE_ALL_CROPS,
	// 	[&world](const application::ClientRequest &request) {
	// 		handle_care_all_crops(request, world);
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::COMPLETE_BUNDLE,
	// 	[&community](const application::ClientRequest &request) {
	// 		handle_complete_bundle(request, community, "bundle_id");
	// 	});
	//
	// handler.register_handler(
	// 	Protocol::Client::Message::Opcode::COMPLETE_ALL_BUNDLES,
	// 	[&community](const application::ClientRequest &request) {
	// 		handle_complete_all_bundles(request, community);
	// 	});
	(void)handler;
	(void)players;
	(void)day;
	(void)world;
	(void)community;
}
} // namespace infrastructure::game