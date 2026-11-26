//
// Created by avril on 2/11/26.
//

#include "crop.h"

#include "server/domain/farming/quality_utils.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace domain::farming
{
constexpr double WATERING_WEIGHT = 0.5;
constexpr double HARVEST_SPEED_WEIGHT = 0.2;
constexpr double LUCK_WEIGHT = 0.3;
constexpr double READY_DELAY_PENALTY = 0.25;
constexpr std::uint8_t MAX_STAGE = 4;

Crop::Crop(CropDefinition definition)
	: definition_(std::move(definition))
	, growth_target_(definition_.growth_days)
{
	if (definition_.growth_days <= 0) {
		throw std::invalid_argument(
			"Los días de crecimiento deben ser mayores que cero");
	}
	if (definition_.waterings_per_day <= 0) {
		throw std::invalid_argument(
			"Los riegos diarios deben ser mayores que cero");
	}
	if (definition_.regrow_days < 0 || definition_.regrow_yield < 0) {
		throw std::invalid_argument(
			"Los días y la producción de rebrote no pueden ser negativos");
	}
	if (definition_.regrow_days > 0 && definition_.regrow_yield == 0) {
		throw std::invalid_argument(
			"Un cultivo con rebrote debe declarar regrowYield");
	}
	if (definition_.regrow_days == 0 && definition_.regrow_yield != 0) {
		throw std::invalid_argument(
			"regrowYield requiere regrowDays mayores que cero");
	}
}

Crop::Crop(CropDefinition definition, const CropState &state)
	: Crop(std::move(definition))
{
	growth_days_done_ = state.growth_days_done;
	cycle_days_ = state.cycle_days;
	watered_days_ = state.watered_days;
	days_ready_ = state.days_ready;
	regrowing_ = state.regrowing;
	harvested_ = state.harvested;
	if (regrowing_) {
		growth_target_ = definition_.regrow_days;
	}
}

const CropDefinition &Crop::get_definition() const noexcept
{
	return definition_;
}

const core::ItemId &Crop::get_product_id() const noexcept
{
	return definition_.product_id;
}

bool Crop::water() noexcept
{
	if (harvested_ || is_ready() ||
	    waterings_today_ >= definition_.waterings_per_day) {
		return false;
	}

	++waterings_today_;
	return true;
}

std::int32_t Crop::get_waterings_today() const noexcept
{
	return waterings_today_;
}

std::int32_t Crop::get_waterings_per_day() const noexcept
{
	return definition_.waterings_per_day;
}

bool Crop::is_watered_today() const noexcept
{
	return waterings_today_ >= definition_.waterings_per_day;
}

bool Crop::needs_water() const noexcept
{
	return !harvested_ && !is_ready() && !is_watered_today();
}

void Crop::advance_day() noexcept
{
	if (harvested_) {
		return;
	}

	if (is_ready()) {
		// Cada día sin cosechar reduce la calidad
		++days_ready_;
		waterings_today_ = 0;
		return;
	}

	++cycle_days_;

	const bool fully_watered = is_watered_today();
	const bool partially_watered = waterings_today_ > 0;
	const bool grows =
		fully_watered ||
		(definition_.tolerates_skipped_watering && partially_watered);

	if (grows) {
		++growth_days_done_;
	}
	if (fully_watered) {
		++watered_days_;
	}

	// El agua no se acumula de un día para otro.
	waterings_today_ = 0;
}

bool Crop::is_ready() const noexcept
{
	return !harvested_ && growth_days_done_ >= growth_target_;
}

bool Crop::is_regrowing() const noexcept
{
	return regrowing_;
}

bool Crop::was_harvested() const noexcept
{
	return harvested_;
}

std::int32_t Crop::get_growth_days_done() const noexcept
{
	return growth_days_done_;
}

std::int32_t Crop::get_growth_days_required() const noexcept
{
	return growth_target_;
}

std::uint8_t Crop::stage() const noexcept
{
	if (is_ready()) {
		return MAX_STAGE;
	}
	if (growth_target_ <= 0) {
		return MAX_STAGE;
	}

	// Calcula proporcionalmente la etapa alcanzada según los días
	// de crecimiento acumulados respecto del crecimiento total requerido.
	const std::int32_t scaled =
		(growth_days_done_ * static_cast<std::int32_t>(MAX_STAGE)) /
		growth_target_;

	// Reserva la etapa máxima exclusivamente para los cultivos listos para
	// cosechar (is_ready() = true).
	return static_cast<std::uint8_t>(std::clamp(
		scaled, 0, static_cast<std::int32_t>(MAX_STAGE) - 1));
}

std::int32_t Crop::get_cycle_days() const noexcept
{
	return cycle_days_;
}

std::int32_t Crop::get_watered_days() const noexcept
{
	return watered_days_;
}

std::int32_t Crop::get_days_ready() const noexcept
{
	return days_ready_;
}

bool Crop::can_harvest() const noexcept
{
	return is_ready();
}

std::optional<HarvestResult>
Crop::preview_harvest(const double luck) const noexcept
{
	if (!can_harvest()) {
		return std::nullopt;
	}

	HarvestResult result;
	result.product_id = definition_.product_id;
	result.quality = quality_with_luck(luck);
	result.regenerates = definition_.regrow_days > 0;

	result.quantity = 1;
	if (regrowing_) {
		result.quantity =
			static_cast<std::uint16_t>(definition_.regrow_yield);
	}

	return result;
}

std::optional<HarvestResult> Crop::harvest(const double luck) noexcept
{
	const std::optional<HarvestResult> result = preview_harvest(luck);
	if (!result) {
		return std::nullopt;
	}

	if (result->regenerates) {
		regrowing_ = true;
		growth_target_ = definition_.regrow_days;
		growth_days_done_ = 0;
		cycle_days_ = 0;
		watered_days_ = 0;
		days_ready_ = 0;
		waterings_today_ = 0;
	} else {
		harvested_ = true;
	}

	return result;
}

double Crop::watering_score() const noexcept
{
	if (cycle_days_ <= 0) {
		return 1.0;
	}
	return std::clamp(static_cast<double>(watered_days_) /
				  static_cast<double>(cycle_days_),
			  0.0, 1.0);
}

double Crop::harvest_speed_score() const noexcept
{
	return std::clamp(1.0 - READY_DELAY_PENALTY *
					  static_cast<double>(days_ready_),
			  0.0, 1.0);
}

Quality Crop::quality_with_luck(const double luck) const noexcept
{
	const double bounded_luck = std::clamp(luck, 0.0, 1.0);
	const double score = WATERING_WEIGHT * watering_score() +
			     HARVEST_SPEED_WEIGHT * harvest_speed_score() +
			     LUCK_WEIGHT * bounded_luck;
	return QualityUtils::quality_from_score(score);
}
} // namespace domain::farming
