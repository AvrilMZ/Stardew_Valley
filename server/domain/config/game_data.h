//
// Created by avril on 28/10/26.
//

#ifndef STARDEW_VALLEY_GAME_DATA_H
#define STARDEW_VALLEY_GAME_DATA_H

#include <cstdint>
#include <string>
#include <vector>

#include "server/domain/community/community_set.h"
#include "server/domain/farming/crop.h"
#include "server/domain/animal/animal.h"
#include "server/domain/item/item.h"
#include "server/domain/market/vendor.h"

namespace domain::config
{
/**
 * @brief Contenido fijo del juego cargado desde data/game_data.toml.
 *
 * Los valores numéricos tuneables no viven acá: están en GameConfig.
 */
struct GameData {
	std::int32_t version{ 1 };
	std::vector<item::Item> items;
	std::vector<core::ItemId> starting_items;
	std::vector<farming::CropDefinition> crops;
	std::vector<animal::AnimalDefinition> animals;
	std::vector<market::Vendor> vendors;
	std::vector<community::CommunitySet> community_sets;
};
} // namespace domain::config

#endif //STARDEW_VALLEY_GAME_DATA_H
