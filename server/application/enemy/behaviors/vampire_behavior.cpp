//
// Created by avrilmz on 11/16/26.
//

#include "vampire_behavior.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace application::enemy
{
VampireBehavior::VampireBehavior(
	const domain::enemy::EnemyKind kind,
	domain::config::GameConfig::EnemyStats stats,
	const domain::enemy::EnemyKind partner_kind,
	const domain::config::GameConfig::Frenzy &frenzy, const bool leader,
	VampireSpawnConfig spawn)
	: StatsEnemyBehavior(std::move(stats))
	, kind_(kind)
	, partner_kind_(partner_kind)
	, frenzy_(frenzy)
	, leader_(leader)
	, spawn_(spawn)
{
}

domain::enemy::EnemyKind VampireBehavior::kind() const noexcept
{
	return kind_;
}

bool VampireBehavior::is_group_leader() const noexcept
{
	return leader_;
}

bool VampireBehavior::requires_full_group() const noexcept
{
	return true;
}

bool VampireBehavior::revived_by_blood() const noexcept
{
	return true;
}

bool VampireBehavior::can_spawn(const int cavern_level,
				const bool unique_present) const noexcept
{
	(void)unique_present;
	return spawn_.spawnable && spawn_.min_cavern_level <= cavern_level;
}

std::int32_t VampireBehavior::spawn_weight() const noexcept
{
	return spawn_.spawn_weight;
}

std::vector<domain::enemy::EnemyKind>
VampireBehavior::group_members(std::mt19937 &rng) const
{
	(void)rng;
	return { kind_, partner_kind_ };
}

void VampireBehavior::link_group(std::vector<domain::enemy::Enemy> &group) const
{
	if (group.size() < 2) {
		return;
	}

	group[0].set_partner_id(group[1].get_id());
	group[1].set_partner_id(group[0].get_id());
}

domain::enemy::DeathResolution
VampireBehavior::death_effect(std::mt19937 &rng) const
{
	domain::enemy::DeathResolution outcome =
		StatsEnemyBehavior::death_effect(rng);
	outcome.request_blood_effect = true;
	outcome.frenzy_partner = true;
	return outcome;
}

void VampireBehavior::apply_frenzy(domain::enemy::Enemy &enemy) const noexcept
{
	if (enemy.get_kind() == domain::enemy::EnemyKind::VampireFemale) {
		enemy.set_speed_multiplier(enemy.get_speed_multiplier() * frenzy_.female_speed_multiplier);
		return;
	}

	enemy.set_damage(std::max<std::int32_t>(
		1, static_cast<std::int32_t>(
			   std::lround(static_cast<double>(enemy.get_damage()) *
				       frenzy_.male_damage_multiplier))));
}
} // namespace application::enemy
