//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_CHEATS_HANDLERS_H
#define STARDEW_VALLEY_CHEATS_HANDLERS_H

#include <string>

#include "server/application/command/cheats/add_gold.h"
#include "server/application/command/cheats/advance_day.h"
#include "server/application/command/cheats/advance_dungeon_level.h"
#include "server/application/command/cheats/care_all_crops.h"
#include "server/application/command/cheats/complete_all_bundles.h"
#include "server/application/command/cheats/complete_bundle.h"
#include "server/application/command/cheats/heal_player.h"
#include "server/application/command/cheats/restore_energy.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
#include "server/application/ports/i_player_manager.h"
#include "server/domain/world/world.h"
#include "server/infrastructure/game/command_handler.h"

namespace infrastructure::game
{
/**
 * @brief Aplica los cheats del servidor.
 */
class CheatsHandlers final {
    public:
	static void register_handlers(
		const CommandHandler &handler,
		const application::ports::IPlayerManager &players,
		const application::day::DayService &day,
		const domain::world::World &world,
		const application::community::CommunityCenterService &community);

	static void handle_add_gold(const application::ClientRequest &request,
				    application::ports::IPlayerManager &players,
				    std::int32_t amount = 1000);

	static void
	handle_heal_player(const application::ClientRequest &request,
			   application::ports::IPlayerManager &players);

	static void
	handle_restore_energy(const application::ClientRequest &request,
			      application::ports::IPlayerManager &players);

	static void
	handle_advance_day(const application::ClientRequest &request,
			   application::day::DayService &day);

	static void
	handle_advance_dungeon_level(const application::ClientRequest &request,
				     domain::world::World &world);

	static void
	handle_care_all_crops(const application::ClientRequest &request,
			      domain::world::World &world);

	static void handle_complete_bundle(
		const application::ClientRequest &request,
		application::community::CommunityCenterService &community,
		const std::string &bundle_id);

	static void handle_complete_all_bundles(
		const application::ClientRequest &request,
		application::community::CommunityCenterService &community);

	CheatsHandlers(const CheatsHandlers &) = delete;
	CheatsHandlers &operator=(const CheatsHandlers &) = delete;
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_CHEATS_HANDLERS_H