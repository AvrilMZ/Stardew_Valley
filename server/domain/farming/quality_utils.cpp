//
// Created by avril on 2/11/26.
//

#include "quality_utils.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <string>

namespace domain::farming
{
constexpr std::array<std::string_view, 5> QUALITY_KEYS{ "base", "good",
							"excellent", "amazing",
							"perfect" };
constexpr std::array<double, 5> DEFAULT_MULTIPLIERS{ 1.0, 1.25, 2.0, 4.0, 8.0 };

constexpr double GOOD_THRESHOLD = 0.45;
constexpr double EXCELLENT_THRESHOLD = 0.60;
constexpr double AMAZING_THRESHOLD = 0.78;
constexpr double PERFECT_THRESHOLD = 0.92;

std::size_t QualityUtils::index_of(const Quality quality) noexcept
{
	const std::size_t index = static_cast<std::size_t>(quality);
	if (index < QUALITY_KEYS.size()) {
		return index;
	}
	return 0;
}

std::string_view QualityUtils::quality_key(const Quality quality) noexcept
{
	return QUALITY_KEYS[index_of(quality)];
}

Quality QualityUtils::quality_from_score(const double score) noexcept
{
	if (score >= PERFECT_THRESHOLD) {
		return Quality::PERFECT;
	}
	if (score >= AMAZING_THRESHOLD) {
		return Quality::AMAZING;
	}
	if (score >= EXCELLENT_THRESHOLD) {
		return Quality::EXCELLENT;
	}
	if (score >= GOOD_THRESHOLD) {
		return Quality::GOOD;
	}
	return Quality::BASE;
}

double QualityUtils::quality_multiplier(
	const Quality quality,
	const std::unordered_map<std::string, double> &multipliers) noexcept
{
	const std::size_t index = index_of(quality);
	const auto it = multipliers.find(std::string{ QUALITY_KEYS[index] });
	if (it != multipliers.end()) {
		return it->second;
	}
	return DEFAULT_MULTIPLIERS[index];
}

std::int32_t QualityUtils::adjusted_price(
	const std::int32_t base_price, const Quality quality,
	const std::unordered_map<std::string, double> &multipliers) noexcept
{
	if (base_price <= 0) {
		return 0;
	}

	const double multiplier = quality_multiplier(quality, multipliers);

	// Aplica el multiplicador al precio base y redondea el resultado
	// al entero más cercano para obtener el precio final.
	// (100 * 1.155 = 115.5 → 116)
	return static_cast<std::int32_t>(
		std::llround(static_cast<double>(base_price) * multiplier));
}
} // namespace domain::farming
