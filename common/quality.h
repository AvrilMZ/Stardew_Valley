#ifndef QUALITY_H
#define QUALITY_H

#include <cstdint>
#include <string_view>

enum class Quality : uint8_t { BASE, GOOD, EXCELLENT, AMAZING, PERFECT };

struct QualityUtils {
	[[nodiscard]] static std::string_view quality_name(
		const Quality quality) noexcept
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
};

#endif // QUALITY_H
