//
// Enemigos que habitan las cavernas.
//

#include "enemy.h"

#include <algorithm>

// Duración de la animación de daño en el cliente: la más larga tiene
// 5 frames (esqueleto y vampiro) a 133 ms cada uno (STEP_MS de la vista).
constexpr double HURT_ANIMATION_SECONDS = 0.67;

namespace domain::enemy
{
void Enemy::take_damage(const int amount)
{
	(void)apply_damage(amount);
}

int Enemy::get_health() const noexcept
{
	return health;
}

std::string_view Enemy::enemy_kind_id(const EnemyKind kind) noexcept
{
	switch (kind) {
	case EnemyKind::Skeleton:
		return "skeleton";
	case EnemyKind::Orc:
		return "orc";
	case EnemyKind::VampireFemale:
		return "vampire_female";
	case EnemyKind::VampireMale:
		return "vampire_male";
	case EnemyKind::Skull:
		return "skull";
	}
	return "skeleton";
}

bool Enemy::is_vampire() const noexcept
{
	return kind == EnemyKind::VampireFemale ||
	       kind == EnemyKind::VampireMale;
}

bool Enemy::can_be_killed() const noexcept
{
	return kind != EnemyKind::Skull;
}

bool Enemy::apply_damage(const std::int32_t amount) noexcept
{
	if (!alive || amount <= 0 || !can_be_killed()) {
		return false;
	}

	health = std::max<std::int32_t>(0, health - amount);
	if (health == 0) {
		alive = false;
	}
	hurt_remaining = HURT_ANIMATION_SECONDS;
	return true;
}

void Enemy::die(const double seconds) noexcept
{
	alive = false;
	revive_remaining = std::max(0.0, seconds);
}

void Enemy::revive() noexcept
{
	alive = true;
	health = max_health;
	revive_remaining = 0.0;
}
} // namespace domain::enemy
