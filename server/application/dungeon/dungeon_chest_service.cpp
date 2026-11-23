//
// Cofres abandonados de las cavernas.
//

#include "dungeon_chest_service.h"

#include <algorithm>
#include <utility>

#include "server/domain/enemy/enemy.h"
#include "server/domain/player/player.h"

namespace application::dungeon
{
DungeonChestService::DungeonChestService(
	player::PlayerManager &players, domain::world::World &world,
	enemy::EnemyService &enemies, const domain::config::GameConfig *config)
	: players_(players)
	, world_(world)
	, enemies_(enemies)
	, config_(config != nullptr ?
			  config->dungeon.chests :
			  domain::config::GameConfig::Dungeon::Chests{})
	, rng_(std::random_device{}())
{
	if (config != nullptr) {
		interaction_radius_ = config->player.interaction_radius;
	}
}

void DungeonChestService::advance_day()
{
	spawn_chests();
}

void DungeonChestService::spawn_chests()
{
	chests_.clear();

	for (domain::world::Map *map : world_.all_maps()) {
		if (map->get_type() != domain::world::MapType::Cavern) {
			continue;
		}

		// Los cofres del día anterior se borraron en todas las cavernas,
		// aunque hoy no aparezca ninguno nuevo.
		changed_maps_.insert(map->get_id());

		// Cofres fijos declarados por el editor en el mapa.
		bool has_fixed_chests = false;
		for (const domain::world::MapElement &element :
		     map->get_elements()) {
			if (element.type !=
			    domain::world::MapElementType::DungeonChest) {
				continue;
			}
			has_fixed_chests = true;
			std::uniform_int_distribution<std::int32_t> amount(
				config_.gold_min, config_.gold_max);
			std::int32_t gold = amount(rng_);

			chests_.push_back(domain::decoration::DungeonChest{
				.id = core::PlaceableId{ next_chest_id_++ },
				.position =
					domain::world::MapPosition{
						.map_id = map->get_id(),
						.coordinate = element.position },
				.gold = gold,
				.opened = false,
			});
		}

		if (has_fixed_chests) {
			continue;
		}

		std::vector<math::Coordinate> candidates;
		for (int y = 0; y < map->get_height(); ++y) {
			for (int x = 0; x < map->get_width(); ++x) {
				const math::Coordinate coordinate{ x, y };
				if (!map->is_walkable(coordinate) ||
				    map->is_blocked(coordinate) ||
				    map->portal_at(coordinate).has_value() ||
				    map->mineral_at(coordinate) != nullptr ||
				    is_occupied(*map, coordinate)) {
					continue;
				}
				candidates.push_back(coordinate);
			}
		}

		if (candidates.empty()) {
			continue;
		}

		std::shuffle(candidates.begin(), candidates.end(), rng_);
		std::uniform_real_distribution<double> probability(0.0, 1.0);
		std::size_t next_candidate = 0;

		for (std::uint32_t index = 0;
		     index < config_.max_per_map &&
		     next_candidate < candidates.size();
		     ++index) {
			if (probability(rng_) >= config_.spawn_chance) {
				continue;
			}

			const math::Coordinate &coordinate =
				candidates[next_candidate++];
			std::uniform_int_distribution<std::int32_t> amount(
				config_.gold_min, config_.gold_max);
			std::int32_t gold = amount(rng_);

			chests_.push_back(domain::decoration::DungeonChest{
				.id = core::PlaceableId{ next_chest_id_++ },
				.position =
					domain::world::MapPosition{
						.map_id = map->get_id(),
						.coordinate = coordinate },
				.gold = gold,
				.opened = false,
			});
		}
	}
}

domain::decoration::DungeonChestOpenResult
DungeonChestService::open_at(const core::PlayerId player_id,
			     const math::Coordinate &coordinate)
{
	domain::decoration::DungeonChestOpenResult result;

	const domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return result;
	}

	const domain::decoration::DungeonChest *chest =
		find_at(player->get_position().map_id, coordinate);
	if (chest == nullptr) {
		return result;
	}

	domain::decoration::DungeonChestOpenResult opened_result =
		open(player_id, chest->id);
	opened_result.handled = true;
	return opened_result;
}

domain::decoration::DungeonChestOpenResult
DungeonChestService::open(const core::PlayerId player_id,
			  const core::PlaceableId chest_id)
{
	domain::decoration::DungeonChestOpenResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr || !player->can_act()) {
		return result;
	}

	domain::decoration::DungeonChest *chest = find_chest(chest_id);
	if (chest == nullptr) {
		return result;
	}

	result.handled = true;
	if (player->get_position().map_id != chest->position.map_id ||
	    player->get_position().coordinate.distance_to(
		    chest->position.coordinate) > interaction_radius_) {
		return result;
	}

	if (chest->opened) {
		return result;
	}

	chest->opened = true;
	changed_maps_.insert(chest->position.map_id);

	result.opened = true;
	if (chest->gold > 0) {
		player->set_gold(player->get_gold() + chest->gold);
		result.gold = chest->gold;
	}

	return result;
}

const std::vector<domain::decoration::DungeonChest> &
DungeonChestService::chests() const noexcept
{
	return chests_;
}

const domain::decoration::DungeonChest *
DungeonChestService::find_at(const core::MapId map_id,
			     const math::Coordinate &coordinate) const noexcept
{
	for (const domain::decoration::DungeonChest &chest : chests_) {
		if (chest.position.map_id == map_id &&
		    // cppcheck-suppress useStlAlgorithm
		    chest.position.coordinate == coordinate) {
			return &chest;
		}
	}
	return nullptr;
}

std::vector<const domain::decoration::DungeonChest *>
DungeonChestService::in_map(const core::MapId map_id) const
{
	std::vector<const domain::decoration::DungeonChest *> result;
	for (const domain::decoration::DungeonChest &chest : chests_) {
		if (chest.position.map_id == map_id) {
			result.push_back(&chest);
		}
	}
	return result;
}

const std::unordered_set<core::MapId> &
DungeonChestService::maps_with_changed_chests() const noexcept
{
	return changed_maps_;
}

void DungeonChestService::clear_changed_maps() noexcept
{
	changed_maps_.clear();
}

domain::decoration::DungeonChest *
DungeonChestService::find_chest(const core::PlaceableId chest_id) noexcept
{
	for (domain::decoration::DungeonChest &chest : chests_) {
		// cppcheck-suppress useStlAlgorithm
		if (chest.id == chest_id) {
			return &chest;
		}
	}
	return nullptr;
}

bool DungeonChestService::is_occupied(const domain::world::Map &map,
				      const math::Coordinate &coordinate) const
{
	for (const domain::player::Player *player : players_.all()) {
		if (player != nullptr &&
		    player->get_position().map_id == map.get_id() &&
		    // cppcheck-suppress useStlAlgorithm
		    player->get_position().coordinate == coordinate) {
			return true;
		}
	}

	for (const domain::enemy::Enemy *enemy : enemies_.all()) {
		if (enemy != nullptr &&
		    enemy->get_position().map_id == map.get_id() &&
		    // cppcheck-suppress useStlAlgorithm
		    enemy->get_position().coordinate == coordinate) {
			return true;
		}
	}

	return false;
}
} // namespace application::dungeon
