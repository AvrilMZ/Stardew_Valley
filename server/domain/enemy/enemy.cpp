//
// Enemigos que habitan las cavernas.
//

#include "enemy.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace domain::enemy
{
// Duración de la animación de daño en el cliente: la más larga tiene
// 5 frames (esqueleto y vampiro) a 133 ms cada uno (STEP_MS de la vista).
constexpr double HURT_ANIMATION_SECONDS = 0.67;
// Duración de la animación de ataque en el cliente. Tiene que ser menor
// que attack_cooldown_seconds (1,2 s)
constexpr double ATTACK_ANIMATION_SECONDS = 0.67;

Enemy::Enemy(const core::EnemyId id, const EnemyKind kind,
	     const world::MapPosition position, const EnemyStats stats) noexcept
	: MovableEntity(position),
	  id_(id),
	  kind_(kind),
	  health_(stats.health, stats.health),
	  damage_(stats.damage),
	  speed_multiplier_(std::max(0.0, stats.speed_multiplier)),
	  flame_(stats.flame)
{
}

std::int32_t Enemy::take_damage(const std::int32_t amount) noexcept
{
	if (!alive_) {
		return 0;
	}

	const std::int32_t applied = health_.take_damage(amount);
	if (applied == 0) {
		return 0;
	}
	if (health_.is_empty()) {
		alive_ = false;
	}
	hurt_remaining_ = HURT_ANIMATION_SECONDS;
	return applied;
}

core::EnemyId Enemy::get_id() const noexcept
{
	return id_;
}

EnemyKind Enemy::get_kind() const noexcept
{
	return kind_;
}

std::int32_t Enemy::get_health() const noexcept
{
	return health_.current();
}

std::int32_t Enemy::get_max_health() const noexcept
{
	return health_.max();
}

std::int32_t Enemy::get_damage() const noexcept
{
	return damage_;
}

double Enemy::get_speed_multiplier() const noexcept
{
	return speed_multiplier_;
}

FlameType Enemy::get_flame() const noexcept
{
	return flame_;
}

bool Enemy::is_alive() const noexcept
{
	return alive_;
}

bool Enemy::is_frenzied() const noexcept
{
	return frenzied_;
}

bool Enemy::is_hurt() const noexcept
{
	return hurt_remaining_ > 0.0;
}

bool Enemy::is_attacking() const noexcept
{
	return attack_remaining_ > 0.0;
}

bool Enemy::is_revive_pending() const noexcept
{
	return revive_remaining_ > 0.0;
}

math::Coordinate Enemy::get_blood_tile() const noexcept
{
	return blood_tile_;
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

Enemy::TickResult Enemy::tick(const double seconds) noexcept
{
	hurt_remaining_ = std::max(0.0, hurt_remaining_ - seconds);
	attack_remaining_ = std::max(0.0, attack_remaining_ - seconds);

	if (alive_) {
		return TickResult::Active;
	}
	if (revive_remaining_ <= 0.0) {
		return TickResult::Waiting;
	}

	revive_remaining_ = std::max(0.0, revive_remaining_ - seconds);
	if (revive_remaining_ > 0.0) {
		return TickResult::Waiting;
	}

	revive();
	return TickResult::Revived;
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
	health_.refill();
	revive_remaining_ = 0.0;
}

void Enemy::revive_after(const double seconds,
			 const math::Coordinate blood_tile) noexcept
{
	blood_tile_ = blood_tile;
	if (seconds <= 0.0) {
		revive();
		return;
	}
	revive_remaining_ = seconds;
}

void Enemy::start_attack() noexcept
{
	attack_remaining_ = ATTACK_ANIMATION_SECONDS;
}

void Enemy::apply_frenzy(const double speed_factor,
			 const double damage_factor) noexcept
{
	frenzied_ = true;
	speed_multiplier_ = std::max(0.0, speed_multiplier_ * speed_factor);
	damage_ = std::max<std::int32_t>(
		1, static_cast<std::int32_t>(std::lround(
			   static_cast<double>(damage_) * damage_factor)));
}
} // namespace domain::enemy
