//
// Combate entre jugadores y enemigos.
//

#include "combat_service.h"

#include <algorithm>
#include <string_view>
#include <utility>

#include "server/application/enemy/enemy_service.h"
#include "server/application/item/item_registry.h"
#include "server/domain/enemy/enemy.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "server/domain/world/map.h"
#include "server/domain/world/world.h"

namespace application::enemy
{
namespace
{
constexpr std::string_view SWORD_TOOL_KIND = "sword";
constexpr double CLICK_TOLERANCE = 1.0;
} // namespace

CombatService::CombatService(player::PlayerManager &players,
			     const item::ItemRegistry &items,
			     domain::world::World &world, EnemyService &enemies,
			     const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, world_(world)
	, enemies_(enemies)
	, combat_(config != nullptr ? config->combat :
				      domain::config::GameConfig::Combat{})
	, ai_(config != nullptr ? config->enemy_ai :
				  domain::config::GameConfig::EnemyAI{})
	, weapon_damage_(
		  config != nullptr ?
			  config->player.weapon_damage :
			  domain::config::GameConfig{}.player.weapon_damage)
	, action_energy_cost_(
		  config != nullptr ? config->player.action_energy_cost : 5)
{
	if (action_energy_cost_ <= 0) {
		action_energy_cost_ = 5;
	}
}

CombatResult CombatService::player_attack(const core::PlayerId player_id,
					  const math::Coordinate &target)
{
	CombatResult result;

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr || !player->can_act()) {
		return result;
	}

	if (!is_sword(selected_item(*player))) {
		return result;
	}

	if (!player->perform_action(action_energy_cost_)) {
		return result;
	}

	// La espada está seleccionada; el clic corresponde al combate aunque
	// no haya un enemigo al alcance.
	result.handled = true;

	domain::world::Map *map =
		world_.find_map(player->get_position().map_id);
	if (map == nullptr || !map->in_bounds(target)) {
		return result;
	}

	if (player->get_position().coordinate.distance_to(target) >
	    combat_.player_attack_radius) {
		return result;
	}

	const domain::enemy::Enemy *enemy = find_attack_target(*player, target);
	if (enemy == nullptr) {
		return result;
	}

	const domain::enemy::AttackOutcome damage =
		enemies_.damage_enemy(enemy->id, weapon_damage_);
	result.hit = damage.hit;
	result.target_died = damage.target_died;
	if (result.hit) {
		result.damage = damage.damage_dealt;
	}

	if (damage.gold_reward > 0) {
		player->set_gold(player->get_gold() + damage.gold_reward);
		result.gold_reward = damage.gold_reward;
	}

	if (damage.target_died) {
		notify_enemy_killed(*enemy, player_id, map->get_cavern_level());
	}

	return result;
}

void CombatService::add_listener(ICombatEventListener *listener) noexcept
{
	if (listener != nullptr) {
		listeners_.push_back(listener);
	}
}

void CombatService::notify_enemy_killed(
	const domain::enemy::Enemy &enemy, const core::PlayerId player_id,
	const std::int32_t cavern_level) const
{
	const domain::community::EnemyDefeat event{
		.player_id = player_id,
		.enemy_id = enemy.id,
		.enemy_type = std::string{ domain::enemy::Enemy::enemy_kind_id(
			enemy.kind) },
		.group_id = enemy.group_id,
		.partner_id = enemy.partner_id,
		.cavern_level = cavern_level,
	};

	for (ICombatEventListener *listener : listeners_) {
		if (listener != nullptr) {
			listener->on_enemy_killed(event);
		}
	}
}

std::vector<EnemyAttackEvent>
CombatService::update(const std::chrono::duration<double> dt)
{
	std::vector<EnemyAttackEvent> events;
	const double seconds = dt.count();
	if (seconds <= 0.0) {
		return events;
	}

	for (const domain::enemy::Enemy *enemy : enemies_.all()) {
		if (enemy == nullptr || !enemy->alive || enemy->damage <= 0) {
			continue;
		}

		double &remaining = attack_cooldowns_[enemy->id];
		if (remaining > 0.0) {
			remaining = std::max(0.0, remaining - seconds);
		}
		if (remaining > 0.0) {
			continue;
		}

		domain::player::Player *target = nearest_player(*enemy);
		if (target == nullptr) {
			continue;
		}

		apply_damage(*target, enemy->damage);
		const bool player_died = target->is_unconscious();
		remaining = std::max(0.0, ai_.attack_cooldown_seconds);

		events.push_back(EnemyAttackEvent{
			.enemy_id = enemy->id,
			.player_id = target->get_id(),
			.damage = enemy->damage,
			.player_died = player_died,
		});
	}

	return events;
}

void CombatService::advance_day()
{
	attack_cooldowns_.clear();
}

std::int32_t
CombatService::apply_damage(domain::capabilities::IDamageable &target,
			    const std::int32_t amount)
{
	if (amount <= 0) {
		return 0;
	}

	const int before = target.get_health();
	target.take_damage(amount);
	const int after = target.get_health();

	return std::max(0, before - after);
}

const domain::item::Item *CombatService::selected_item(
	const domain::player::Player &player) const noexcept
{
	const domain::inventory::InventorySlot *slot =
		player.get_selected_item();
	if (slot == nullptr) {
		return nullptr;
	}
	return items_.find(slot->id);
}

bool CombatService::is_sword(const domain::item::Item *item) noexcept
{
	return item != nullptr && item->is_tool() &&
	       item->tool_kind.has_value() &&
	       *item->tool_kind == SWORD_TOOL_KIND;
}

const domain::enemy::Enemy *
CombatService::find_attack_target(const domain::player::Player &player,
				  const math::Coordinate &target) const
{
	const domain::world::MapPosition &position = player.get_position();
	const domain::enemy::Enemy *best = nullptr;
	double best_click_distance = CLICK_TOLERANCE;

	for (const domain::enemy::Enemy *enemy :
	     enemies_.in_map(position.map_id)) {
		if (enemy == nullptr || !enemy->alive) {
			continue;
		}

		if (enemy->position.coordinate.distance_to(
			    position.coordinate) >
		    combat_.player_attack_radius) {
			continue;
		}

		const double click_distance =
			enemy->position.coordinate.distance_to(target);
		if (click_distance <= best_click_distance) {
			best_click_distance = click_distance;
			best = enemy;
		}
	}

	return best;
}

domain::player::Player *
CombatService::nearest_player(const domain::enemy::Enemy &enemy) const
{
	domain::player::Player *nearest = nullptr;
	double best_distance = ai_.attack_radius;

	for (domain::player::Player *player : players_.all()) {
		if (player == nullptr || !player->can_act() ||
		    player->get_position().map_id != enemy.position.map_id) {
			continue;
		}

		const double distance = enemy.position.coordinate.distance_to(
			player->get_position().coordinate);
		if (distance <= best_distance) {
			best_distance = distance;
			nearest = player;
		}
	}

	return nearest;
}
} // namespace application::enemy
