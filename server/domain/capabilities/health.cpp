//
// Created by avrilmz on 11/24/26.
//

#include "health.h"

namespace domain::capabilities
{
Health::Health(const std::int32_t current, const std::int32_t max) noexcept
	: max_(std::max<std::int32_t>(max, 1)),
	  current_(std::clamp(current, 0, max_))
{
}

[[nodiscard]] std::int32_t Health::current() const noexcept
{
	return current_;
}

[[nodiscard]] std::int32_t Health::max() const noexcept
{
	return max_;
}

[[nodiscard]] bool Health::is_empty() const noexcept
{
	return current_ == 0;
}

[[nodiscard]] std::int32_t
Health::take_damage(const std::int32_t amount) noexcept
{
	if (amount <= 0) {
		return 0;
	}
	const std::int32_t applied = std::min(current_, amount);
	current_ -= applied;
	return applied;
}

void Health::heal(const std::int32_t amount) noexcept
{
	if (amount <= 0) {
		return;
	}
	current_ += std::min(amount, max_ - current_);
}

void Health::refill() noexcept
{
	current_ = max_;
}

void Health::set_max(const std::int32_t max) noexcept
{
	max_ = std::max<std::int32_t>(max, 1);
	current_ = std::clamp(current_, 0, max_);
}

void Health::set_current(const std::int32_t current) noexcept
{
	current_ = std::clamp(current, 0, max_);
}
} // namespace domain::capabilities