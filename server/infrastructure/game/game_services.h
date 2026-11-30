#ifndef STARDEW_VALLEY_GAME_SERVICES_H
#define STARDEW_VALLEY_GAME_SERVICES_H

#include <cstdint>
#include <vector>

#include "server/application/animal/animal_registry.h"
#include "server/application/animal/animal_service.h"
#include "server/application/community/community_center_service.h"
#include "server/application/day/day_service.h"
#include "server/application/decoration/common_chest_service.h"
#include "server/application/decoration/decoration_service.h"
#include "server/application/dungeon/dungeon_chest_service.h"
#include "server/application/dungeon/dungeon_service.h"
#include "server/application/dungeon/trap_service.h"
#include "server/application/enemy/combat_service.h"
#include "server/application/enemy/enemy_service.h"
#include "server/application/farming/farm_service.h"
#include "server/application/inventory/inventory_service.h"
#include "server/application/item/item_registry.h"
#include "server/application/market/market_service.h"
#include "server/application/mining/mining_service.h"
#include "server/application/player/player_manager.h"
#include "server/application/time/time_events.h"
#include "server/application/time/time_service.h"
#include "server/domain/config/game_data.h"
#include "server/domain/world/world.h"

namespace infrastructure::game
{

/**
 * @brief Datos con los que se crean los servicios de una partida.
 */
struct GameServicesSetup {
	const application::item::ItemRegistry &items;
	const application::farming::CropRegistry &crops;
	const application::animal::AnimalRegistry &animals;
	const std::vector<domain::community::CommunitySet> &community_sets;
	const std::vector<domain::market::Vendor> &vendors;
	std::uint32_t initial_day{ 0 };
	double game_minutes_per_real_second{ 0.0 };
	int action_energy_cost{ 0 };
	const domain::config::GameConfig &config;
};

/**
 * @brief Servicios de una partida.
 *
 * Crea todos los servicios necesarios para el desarrollo de una partida.
 * No tiene lógica propia: el GameLoop los actualiza en cada tick y los
 * handlers los usan para atender los mensajes.
 */
struct GameServices {
	application::inventory::InventoryService inventory;
	application::decoration::DecorationService decorations;
	application::chest::CommonChestService common_chests;
	application::farming::FarmService farm;
	application::animal::AnimalService animals;
	application::mining::MiningService mining;
	application::community::CommunityCenterService community;
	application::enemy::EnemyService enemies;
	application::enemy::CombatService combat;
	application::dungeon::DungeonChestService dungeon_chests;
	application::dungeon::DungeonService dungeon;
	application::dungeon::TrapService traps;
	application::market::MarketService market;
	application::time::TimeEvents time_events;
	application::time::TimeService time;
	application::day::DayService day;

	GameServices(application::player::PlayerManager &players,
		     domain::world::World &world,
		     const GameServicesSetup &setup);

	GameServices(const GameServices &) = delete;
	GameServices &operator=(const GameServices &) = delete;
};

} // namespace infrastructure::game

#endif //STARDEW_VALLEY_GAME_SERVICES_H
