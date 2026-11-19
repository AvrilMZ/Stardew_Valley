#ifndef QUALITY_H
#define QUALITY_H

#include <cstdint>
#include <string_view>
#include <optional>

enum class Quality : uint8_t { BASE, GOOD, EXCELLENT, AMAZING, PERFECT };

struct QualityUtils {
	[[nodiscard]] static std::string_view
	quality_name(const Quality quality) noexcept
	{
		switch (quality) {
		case Quality::BASE:
			return "base";
		case Quality::GOOD:
			return "good";
		case Quality::EXCELLENT:
			return "excellent";
		case Quality::AMAZING:
			return "amazing";
		case Quality::PERFECT:
			return "perfect";
		}
		return "base";
	}

	/**
	 * @brief Iterates every Quality value from BASE to PERFECT, assuming
	 * that PERFECT is the last one. If a new value is added, it must be
	 * changed in the for condition.
	 */
	[[nodiscard]] static std::optional<Quality>
	quality_from_name(const std::string_view &name) noexcept
	{
		for (uint8_t i = 0; i <= static_cast<uint8_t>(Quality::PERFECT);
		     i++) {
			const Quality quality = static_cast<Quality>(i);
			if (quality_name(quality) == name) {
				return quality;
			}
		}
		return std::nullopt;
	}
};

#endif // QUALITY_H
