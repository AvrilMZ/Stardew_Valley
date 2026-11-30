//
// Created by avril on 12/10/26.
//
#include "player.h"

#include <algorithm>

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
	: MovableEntity(spawn)
	, id_(id)
	, character_(character)
	, health_(vitals.health, vitals.max_health)
	, energy_(std::max(vitals.energy, 0))
	, max_energy_(std::max(vitals.max_energy, 1))
	, unconscious_(false)
{
	energy_ = clamp_to_max(energy_, max_energy_);
	unconscious_ = health_.is_empty() || energy_ == 0;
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

std::int32_t Player::get_health() const noexcept
{
	return health_.current();
}

int Player::get_max_health() const noexcept
{
	return health_.max();
}

std::int32_t Player::take_damage(const std::int32_t amount)
{
	const std::int32_t applied = health_.take_damage(amount);
	if (applied == 0) {
		return 0;
	}
	if (health_.is_empty()) {
		collapse();
	}
	set_stats_changed(true);
	return applied;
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
	health_.set_max(vitals.max_health);
	health_.set_current(vitals.health);
	max_energy_ = std::max(vitals.max_energy, 1);
	energy_ = clamp_to_max(vitals.energy, max_energy_);
	unconscious_ = health_.is_empty() || energy_ == 0;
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
	health_.refill();
	energy_ = max_energy_;
	unconscious_ = false;
	sleeping_ = true;
	set_moving(false);
	set_stats_changed(true);
}

void Player::wake_up(const bool rested) noexcept
{
	if (rested) {
		health_.refill();
		energy_ = max_energy_;
	} else {
		health_.set_current(std::max(health_.max() / 2, 1));
		energy_ = std::max(max_energy_ / 2, 1);
	}
	unconscious_ = false;
	sleeping_ = false;
	set_moving(false);
	set_stats_changed(true);
}

void Player::collapse() noexcept
{
	unconscious_ = true;
	set_moving(false);
}

bool Player::is_low_energy() const noexcept
{
	return static_cast<long long>(energy_) * 100 <=
	       static_cast<long long>(max_energy_) * LOW_ENERGY_PERCENT;
}

bool Player::is_low_health() const noexcept
{
	return static_cast<long long>(health_.current()) * 100 <=
	       static_cast<long long>(health_.max()) * LOW_HEALTH_PERCENT;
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

bool Player::is_map_open() const noexcept
{
	return map_open_;
}

void Player::set_map_open(bool map_open) noexcept
{
	map_open_ = map_open;
}

} // namespace domain::player
