//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_GAME_DATA_H
#define STARDEW_VALLEY_GAME_DATA_H

#include <cstdint>
#include <string>
#include <vector>

#include "server/domain/community/community_set.h"
#include "server/domain/item/item.h"
#include "server/domain/market/vendor.h"

namespace domain::config
{
/**
 * @brief Cultivo declarado en el contenido del juego.
 */
struct Crop {
	std::string id;
	core::ItemId seed_id{};
	core::ItemId product_id{};
	std::int32_t growth_days{ 0 };
	std::int32_t waterings_per_day{ 0 };
	std::int32_t regrow_days{ 0 };
	std::int32_t regrow_yield{ 0 };
	bool tolerates_skipped_watering{ false };
	std::string notes;
};

/**
 * @brief Animal declarado en el contenido del juego.
 */
struct Animal {
	std::string id;
	std::string name;
	core::ItemId product_id{};
	bool requires_interaction{ false };
	std::string interaction_name;
	std::string notes;
};

/**
 * @brief Contenido fijo del juego cargado desde data/game_data.toml.
 *
 * Los valores numéricos tuneables no viven acá: están en GameConfig.
 */
struct GameData {
	std::int32_t version{ 1 };
	std::vector<domain::item::Item> items;
	std::vector<core::ItemId> starting_items;
	std::vector<Crop> crops;
	std::vector<Animal> animals;
	std::vector<domain::market::Vendor> vendors;
	std::vector<domain::community::CommunitySet> community_sets;
};
} // namespace domain::config

#endif //STARDEW_VALLEY_GAME_DATA_H
