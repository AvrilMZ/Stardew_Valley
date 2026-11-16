//
// Created by avrilmz on 11/16/26.
//

#include "orc_behavior.h"

#include <algorithm>

namespace application::enemy
{
domain::enemy::EnemyKind OrcBehavior::kind() const noexcept
{
	return domain::enemy::EnemyKind::Orc;
}

std::vector<domain::enemy::EnemyKind>
OrcBehavior::group_members(std::mt19937 &rng) const
{
	const std::int32_t min_group =
		std::max<std::int32_t>(1, stats().min_group);
	const std::int32_t max_group = std::max(min_group, stats().max_group);

	std::uniform_int_distribution<std::int32_t> count(min_group, max_group);
	return std::vector<domain::enemy::EnemyKind>(
		static_cast<std::size_t>(count(rng)), kind());
}
} // namespace application::enemy
