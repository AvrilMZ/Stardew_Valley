//
// Created by avril on 12/10/26.
//
#include "player.h"

#include <algorithm>

#include "common/config.h"

namespace domain::player
{
namespace
{
constexpr int LOW_ENERGY_PERCENT = 10;
constexpr int LOW_HEALTH_PERCENT = 20;

int clamp_to_max(const int value, const int max_value) noexcept
{
	return std::min(std::max(value, 0), max_value);
}
} // namespace

Player::Player(const core::PlayerId id,
	       const Customization::Character &character,
	       world::MapPosition spawn, const Vitals vitals)
	: id_(id)
	, character_(character)
	, pos_(spawn)
	, units_(spawn.coordinate.x * UNITS_PER_TILE,
		 spawn.coordinate.y * UNITS_PER_TILE)
	, health_(std::max(vitals.health, 0))
	, max_health_(std::max(vitals.max_health, 1))
	, energy_(std::max(vitals.energy, 0))
	, max_energy_(std::max(vitals.max_energy, 1))
	, unconscious_(false)
{
	health_ = clamp_to_max(health_, max_health_);
	energy_ = clamp_to_max(energy_, max_energy_);
	unconscious_ = health_ == 0 || energy_ == 0;
}

core::PlayerId Player::get_id() const noexcept
{
	return id_;
}

std::string_view Player::get_name() const noexcept
{
	return character_.name;
}

const Customization::Character &Player::get_character() const noexcept
{
	return character_;
}

world::MapPosition Player::get_position() const noexcept
{
	return pos_;
}

math::Coordinate Player::get_units() const noexcept
{
	return units_;
}

void Player::set_units(const math::Coordinate units) noexcept
{
	units_ = units;
	// El tile cambia recién cuando el jugador llega por completo al
	// siguiente, igual que cuando se movía de a un tile.
	if (units.x % UNITS_PER_TILE == 0 && units.y % UNITS_PER_TILE == 0) {
		pos_.coordinate = math::Coordinate{ units.x / UNITS_PER_TILE,
						    units.y / UNITS_PER_TILE };
	}
}

const MovementState &Player::get_movement() const noexcept
{
	return movement_;
}

int Player::get_health() const noexcept
{
	return health_;
}

int Player::get_max_health() const noexcept
{
	return max_health_;
}

void Player::take_damage(const int amount)
{
	if (amount <= 0) {
		return;
	}

	health_ = std::max(health_ - amount, 0);
	if (health_ == 0) {
		collapse();
	}
	set_stats_changed(true);
}

int Player::get_energy() const noexcept
{
	return energy_;
}

int Player::get_max_energy() const noexcept
{
	return max_energy_;
}

bool Player::is_unconscious() const noexcept
{
	return unconscious_;
}

bool Player::is_sleeping() const noexcept
{
	return sleeping_;
}

bool Player::can_act() const noexcept
{
	return !unconscious_ && !sleeping_;
}

double Player::get_speed_multiplier() const noexcept
{
	return is_low_energy() ? 0.5 : 1.0;
}

double Player::get_effectiveness_multiplier() const noexcept
{
	return is_low_health() ? 0.5 : 1.0;
}

int Player::effective_value(const int base_value) const noexcept
{
	const auto non_negative = std::max(base_value, 0);
	return static_cast<int>(static_cast<double>(non_negative) *
				get_effectiveness_multiplier());
}

void Player::set_vitals(const Vitals &vitals) noexcept
{
	max_health_ = std::max(vitals.max_health, 1);
	max_energy_ = std::max(vitals.max_energy, 1);
	health_ = clamp_to_max(vitals.health, max_health_);
	energy_ = clamp_to_max(vitals.energy, max_energy_);
	unconscious_ = health_ == 0 || energy_ == 0;
	set_stats_changed(true);
}

void Player::consume_energy(const int amount) noexcept
{
	if (unconscious_ || amount <= 0) {
		return;
	}

	energy_ = std::max(energy_ - amount, 0);
	if (energy_ == 0) {
		collapse();
	}
	set_stats_changed(true);
}

bool Player::perform_action(const int energy_cost) noexcept
{
	if (!can_act()) {
		return false;
	}

	consume_energy(energy_cost);
	return true;
}

void Player::sleep() noexcept
{
	health_ = max_health_;
	energy_ = max_energy_;
	unconscious_ = false;
	sleeping_ = true;
	movement_.is_moving = false;
	set_stats_changed(true);
}

void Player::wake_up(const bool rested) noexcept
{
	if (rested) {
		health_ = max_health_;
		energy_ = max_energy_;
	} else {
		health_ = std::max(max_health_ / 2, 1);
		energy_ = std::max(max_energy_ / 2, 1);
	}
	unconscious_ = false;
	sleeping_ = false;
	movement_.is_moving = false;
	set_stats_changed(true);
}

void Player::collapse() noexcept
{
	unconscious_ = true;
	movement_.is_moving = false;
}

bool Player::is_low_energy() const noexcept
{
	return static_cast<long long>(energy_) * 100 <=
	       static_cast<long long>(max_energy_) * LOW_ENERGY_PERCENT;
}

bool Player::is_low_health() const noexcept
{
	return static_cast<long long>(health_) * 100 <=
	       static_cast<long long>(max_health_) * LOW_HEALTH_PERCENT;
}

void Player::set_position(const world::MapPosition p)
{
	pos_ = p;
	units_ = math::Coordinate{ p.coordinate.x * UNITS_PER_TILE,
				   p.coordinate.y * UNITS_PER_TILE };
}

std::int32_t Player::get_gold() const noexcept
{
	return gold_;
}

void Player::set_gold(const std::int32_t gold) noexcept
{
	gold_ = gold;
	set_stats_changed(true);
}

void Player::set_moving(const bool moving) noexcept
{
	movement_.is_moving = moving;
}

void Player::set_direction(const core::Direction d) noexcept
{
	movement_.direction = d;
}

inventory::Inventory &Player::get_inventory() noexcept
{
	return inventory_;
}

const inventory::Inventory &Player::get_inventory() const noexcept
{
	return inventory_;
}

bool Player::select_slot(const std::size_t slot) noexcept
{
	if (slot >= inventory_.capacity()) {
		return false;
	}
	if (slot != selected_slot_) {
		selected_slot_ = slot;
		inventory_.set_changed(true);
	}
	return true;
}

std::size_t Player::get_selected_slot() const noexcept
{
	return selected_slot_;
}

const inventory::InventorySlot *Player::get_selected_item() const noexcept
{
	if (selected_slot_ >= inventory_.capacity()) {
		return nullptr;
	}
	const inventory::InventorySlot &slot = inventory_.at(selected_slot_);
	if (slot.empty()) {
		return nullptr;
	}
	return &slot;
}

bool Player::stats_have_changed() const noexcept
{
	return stats_changed_;
}

void Player::set_stats_changed(bool new_stats_changed) noexcept
{
	stats_changed_ = new_stats_changed;
}

} // namespace domain::player
