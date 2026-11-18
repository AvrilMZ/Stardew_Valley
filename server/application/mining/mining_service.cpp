//
// Created by avril on 15/11/26.
//

#include "mining_service.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"

namespace application::mining
{
constexpr std::string_view PICKAXE_TOOL_KIND = "pickaxe";

MiningService::MiningService(ports::IPlayerManager &players,
			     const item::ItemRegistry &items,
			     domain::world::World &world,
			     const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, world_(world)
	, mining_(config->mining)
	, action_energy_cost_(config->player.action_energy_cost)
	, rng_(std::random_device{}())
{
	if (mining_.minerals.empty()) {
		mining_ = domain::config::GameConfig::Mining{};
	}
}

MiningResult
MiningService::use_selected_tool(const core::PlayerId player_id,
				 const math::Coordinate &target) const
{
	MiningResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr || !is_pickaxe(selected_item(*player))) {
		return result;
	}

	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	result.handled = true;

	const std::optional<domain::world::MapPosition> resolved =
		resolve_target(*player, target);
	if (!resolved) {
		return result;
	}

	domain::world::Map *map = world_.find_map(resolved->map_id);
	if (map == nullptr) {
		return result;
	}

	const domain::mining::MineralNode *node =
		map->mineral_at(resolved->coordinate);
	if (node == nullptr) {
		return result;
	}

	const core::ItemId mineral_id = node->mineral_id;
	const std::int32_t hits_remaining = node->hits_remaining;
	const bool depletes = hits_remaining <= 1;

	// Necesario validar el inventario cuando el golpe agota el nodo
	const domain::item::Item *item = items_.find(mineral_id);
	if (depletes) {
		if (item == nullptr) {
			return result;
		}

		const domain::item::ItemStack stack{ mineral_id, 1,
						     Quality::BASE };
		if (player->get_inventory().free_space_for(
			    stack, item->max_stack) < 1) {
			return result;
		}
	}

	// El nodo recibe el golpe después de comprobar que el jugador
	// puede recolectar el mineral si este se agota.
	if (!map->hit_mineral(resolved->coordinate)) {
		return result;
	}

	result.success = true;
	result.mineral_id = mineral_id;
	result.depleted = depletes;
	result.hits_remaining = depletes ? 0 : std::max(0, hits_remaining - 1);

	if (!depletes) {
		return result;
	}

	std::uniform_real_distribution<double> probability(0.0, 1.0);

	const domain::config::GameConfig::MineralStats *stats =
		mineral_stats(mineral_id);
	if (stats != nullptr && stats->break_chance > 0.0 &&
	    probability(rng_) < stats->break_chance) {
		// El material se rompe y no puede obtenerse.
		result.broke = true;
		return result;
	}

	const domain::item::ItemStack stack{ mineral_id, 1, Quality::BASE };
	const std::uint16_t remaining =
		player->get_inventory().add(stack, item->max_stack);
	result.item_obtained = remaining == 0;

	// La aparición de una manada se evalúa independientemente
	// de la obtención del mineral.
	if (stats != nullptr && stats->orc_herd_chance > 0.0 &&
	    probability(rng_) < stats->orc_herd_chance) {
		result.orc_herd = true;
	}

	return result;
}

void MiningService::advance_day() const
{
	spawn_minerals();
}

void MiningService::spawn_minerals() const
{
	for (domain::world::Map *map : world_.all_maps()) {
		spawn_in_map(*map);
	}
}

const domain::item::Item *MiningService::selected_item(
	const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}

	return items_.find(slot->id);
}

bool MiningService::is_pickaxe(const domain::item::Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == PICKAXE_TOOL_KIND;
}

const domain::config::GameConfig::MineralStats *
MiningService::mineral_stats(const core::ItemId &id) const noexcept
{
	const auto found = mining_.minerals.find(id.value());
	if (found == mining_.minerals.end()) {
		return nullptr;
	}
	return &found->second;
}

std::optional<domain::world::MapPosition>
MiningService::resolve_target(const domain::player::Player &player,
			      const math::Coordinate &clicked) const
{
	const domain::world::MapPosition &position = player.get_position();
	domain::world::Map *map = world_.find_map(position.map_id);
	if (map == nullptr || !map->in_bounds(clicked)) {
		return std::nullopt;
	}

	if (position.coordinate.distance_to(clicked) > mining_.action_radius) {
		return std::nullopt;
	}

	return domain::world::MapPosition{ .map_id = position.map_id,
					   .coordinate = clicked };
}

std::vector<MiningService::MineralOption>
MiningService::options_for(const domain::world::Map &map) const
{
	std::vector<MineralOption> options;
	for (const auto &entry : mining_.minerals) {
		const domain::config::GameConfig::MineralStats &stats =
			entry.second;
		if (stats.spawn_weight <= 0 ||
		    stats.min_cavern_level > map.get_cavern_level()) {
			continue;
		}

		const core::ItemId id{ entry.first };
		if (items_.find(id) == nullptr) {
			continue;
		}
		options.push_back(MineralOption{
			.id = entry.first, .weight = stats.spawn_weight });
	}
	return options;
}

void MiningService::spawn_in_zone(domain::world::Map &map,
				  const domain::world::SpawnZone &zone) const
{
	if (zone.type != domain::world::SpawnZoneType::Minerals ||
	    mining_.spawn_density <= 0.0 || mining_.max_nodes_per_zone == 0) {
		return;
	}

	const std::vector<MineralOption> options = options_for(map);
	if (options.empty()) {
		return;
	}

	std::vector<math::Coordinate> occupied;
	for (const domain::player::Player *player : players_.all()) {
		if (player != nullptr &&
		    player->get_position().map_id == map.get_id()) {
			occupied.push_back(player->get_position().coordinate);
		}
	}

	std::vector<math::Coordinate> candidates;
	for (int y = zone.origin.y; y < zone.origin.y + zone.height; ++y) {
		for (int x = zone.origin.x; x < zone.origin.x + zone.width;
		     ++x) {
			const math::Coordinate coordinate{ x, y };
			if (zone.contains(coordinate) &&
			    map.can_place_mineral(coordinate)) {
				candidates.push_back(coordinate);
			}
		}
	}
	if (candidates.empty()) {
		return;
	}

	// Mezcla las posiciones para evitar que los minerales aparezcan
	// siempre con el mismo patrón dentro de la zona.
	std::shuffle(candidates.begin(), candidates.end(), rng_);

	const std::size_t max_nodes =
		static_cast<std::size_t>(mining_.max_nodes_per_zone);

	// Calcula la cantidad de nodos en función de las posiciones disponibles
	// y la densidad configurada.
	std::size_t count = static_cast<std::size_t>(
		std::lround(static_cast<double>(candidates.size()) *
			    mining_.spawn_density));
	if (count == 0) {
		count = 1;
	}
	count = std::min(count, max_nodes);
	count = std::min(count, candidates.size());

	// Probabilidad relativa de aparición de cada mineral
	std::vector<double> weights;
	weights.reserve(options.size());
	for (const MineralOption &option : options) {
		weights.push_back(static_cast<double>(option.weight));
	}
	std::discrete_distribution<std::size_t> pick(weights.begin(),
						     weights.end());

	for (std::size_t index = 0; index < count; ++index) {
		const MineralOption &option = options[pick(rng_)];
		const auto stats = mineral_stats(core::ItemId{ option.id });

		// Si no hay estadísticas configuradas para el mineral,
		// utiliza un único golpe como valor predeterminado.
		const std::int32_t hits = stats != nullptr ? stats->hits : 1;

		(void)map.place_mineral(
			candidates[index],
			domain::mining::MineralNode{
				.mineral_id = core::ItemId{ option.id },
				.hits_remaining = hits,
			});
	}
}

void MiningService::spawn_in_map(domain::world::Map &map) const
{
	map.clear_minerals();
	for (const domain::world::SpawnZone &zone : map.get_spawn_zones()) {
		spawn_in_zone(map, zone);
	}
}
} // namespace application::mining
