//
// Enemigos que habitan las cavernas.
//

#include "enemy.h"

#include <algorithm>
#include <utility>

// Duración de la animación de daño en el cliente: la más larga tiene
// 5 frames (esqueleto y vampiro) a 133 ms cada uno (STEP_MS de la vista).
constexpr double HURT_ANIMATION_SECONDS = 0.67;
// Duración de la animación de ataque en el cliente. Tiene que ser menor
// que attack_cooldown_seconds (1,2 s)
constexpr double ATTACK_ANIMATION_SECONDS = 0.67;

namespace domain::enemy
{
void Enemy::take_damage(const int amount)
{
	(void)apply_damage(amount);
}

int Enemy::get_health() const noexcept
{
	return health_;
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
	return kind_ == EnemyKind::VampireFemale ||
	       kind_ == EnemyKind::VampireMale;
}

bool Enemy::can_be_killed() const noexcept
{
	return kind_ != EnemyKind::Skull;
}

bool Enemy::apply_damage(const std::int32_t amount) noexcept
{
	if (!alive_ || amount <= 0 || !can_be_killed()) {
		return false;
	}

	health_ = std::max<std::int32_t>(0, health_ - amount);
	if (health_ == 0) {
		alive_ = false;
	}
	hurt_remaining_ = HURT_ANIMATION_SECONDS;
	return true;
}

void Enemy::die(const double seconds) noexcept
{
	alive_ = false;
	set_moving(false);
	revive_remaining_ = std::max(0.0, seconds);
}

void Enemy::revive() noexcept
{
	alive_ = true;
	health_ = max_health_;
	revive_remaining_ = 0.0;
}

core::EnemyId Enemy::get_id() const noexcept
{
	return id_;
}

void Enemy::set_id(const core::EnemyId id) noexcept
{
	id_ = id;
}

EnemyKind Enemy::get_kind() const noexcept
{
	return kind_;
}

void Enemy::set_kind(const EnemyKind kind) noexcept
{
	kind_ = kind;
}

std::int32_t Enemy::get_max_health() const noexcept
{
	return max_health_;
}

void Enemy::set_max_health(const std::int32_t max_health) noexcept
{
	max_health_ = max_health;
}

void Enemy::set_health(const std::int32_t health) noexcept
{
	health_ = health;
}

std::int32_t Enemy::get_damage() const noexcept
{
	return damage_;
}

void Enemy::set_damage(const std::int32_t damage) noexcept
{
	damage_ = damage;
}

double Enemy::get_speed_multiplier() const noexcept
{
	return speed_multiplier_;
}

void Enemy::set_speed_multiplier(const double speed_multiplier) noexcept
{
	speed_multiplier_ = speed_multiplier;
}

FlameType Enemy::get_flame() const noexcept
{
	return flame_;
}

void Enemy::set_flame(const FlameType flame) noexcept
{
	flame_ = flame;
}

bool Enemy::is_alive() const noexcept
{
	return alive_;
}

void Enemy::set_alive(const bool alive) noexcept
{
	alive_ = alive;
}

bool Enemy::is_frenzied() const noexcept
{
	return frenzied_;
}

void Enemy::set_frenzied(const bool frenzied) noexcept
{
	frenzied_ = frenzied;
}

double Enemy::get_revive_remaining() const noexcept
{
	return revive_remaining_;
}

void Enemy::set_revive_remaining(const double seconds) noexcept
{
	revive_remaining_ = seconds;
}

double Enemy::get_hurt_remaining() const noexcept
{
	return hurt_remaining_;
}

void Enemy::set_hurt_remaining(const double seconds) noexcept
{
	hurt_remaining_ = seconds;
}

double Enemy::get_attack_remaining() const noexcept
{
	return attack_remaining_;
}

void Enemy::set_attack_remaining(const double seconds) noexcept
{
	attack_remaining_ = seconds;
}

void Enemy::start_attack() noexcept
{
	attack_remaining_ = ATTACK_ANIMATION_SECONDS;
}

const std::optional<core::EnemyId> &Enemy::get_partner_id() const noexcept
{
	return partner_id_;
}

void Enemy::set_partner_id(std::optional<core::EnemyId> partner_id) noexcept
{
	partner_id_ = std::move(partner_id);
}

const std::optional<core::EnemyGroupId> &Enemy::get_group_id() const noexcept
{
	return group_id_;
}

void Enemy::set_group_id(std::optional<core::EnemyGroupId> group_id) noexcept
{
	group_id_ = std::move(group_id);
}
} // namespace domain::enemy
