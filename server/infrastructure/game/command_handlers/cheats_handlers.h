//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_CHEATS_HANDLERS_H
#define STARDEW_VALLEY_CHEATS_HANDLERS_H

#include <string>

#include "server/application/command/cheats/add_gold.h"
#include "server/application/command/cheats/advance_day.h"
#include "server/application/command/cheats/advance_dungeon_level.h"
#include "server/application/animal/animal_service.h"
#include "server/application/command/cheats/care_all_animals.h"
#include "server/application/command/cheats/care_all_crops.h"
#include "server/application/command/cheats/complete_all_bundles.h"
#include "server/application/command/cheats/complete_bundle.h"
#include "server/application/command/cheats/heal_player.h"
#include "server/application/command/cheats/restore_energy.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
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
		CommandHandler &handler,
		application::player::PlayerManager &players,
		application::day::DayService &day, domain::world::World &world,
		application::community::CommunityCenterService &community,
		application::animal::AnimalService &animals);

	static void
	handle_add_gold(const application::ClientRequest &request,
			application::player::PlayerManager &players);

	static void
	handle_heal_player(const application::ClientRequest &request,
			   application::player::PlayerManager &players);

	static void
	handle_restore_energy(const application::ClientRequest &request,
			      application::player::PlayerManager &players);

	static void
	handle_advance_day(const application::ClientRequest &request,
			   application::day::DayService &day);

	static void
	handle_advance_dungeon_level(const application::ClientRequest &request,
				     domain::world::World &world);

	static void
	handle_care_all_crops(const application::ClientRequest &request,
			      domain::world::World &world);

	static void
	handle_care_all_animals(
		const application::ClientRequest &request,
		application::animal::AnimalService &animals);

	static void handle_complete_bundle(
		const application::ClientRequest &request,
		application::community::CommunityCenterService &community);

	static void handle_complete_all_bundles(
		const application::ClientRequest &request,
		application::community::CommunityCenterService &community);

	CheatsHandlers(const CheatsHandlers &) = delete;
	CheatsHandlers &operator=(const CheatsHandlers &) = delete;
};
} // namespace infrastructure::game

#endif // STARDEW_VALLEY_CHEATS_HANDLERS_H
