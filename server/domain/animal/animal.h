//
// Instancia de un animal de granja.
//

#ifndef STARDEW_VALLEY_ANIMAL_H
#define STARDEW_VALLEY_ANIMAL_H

#include <cstdint>
#include <optional>

#include "server/core/types.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/movement/movable_entity.h"

namespace domain::animal
{
struct AnimalDefinition {
	core::AnimalId species{};
	core::ItemId product_id{};
	bool requires_interaction{ false };
	std::uint32_t max_per_farm{ 0 };
	std::uint32_t production_days{ 1 };

	// Parámetros de divague.
	double move_speed_tiles_per_second{ 0.0 };
	double pause_min_seconds{ 0.0 };
	double pause_max_seconds{ 0.0 };
};

class Animal : public world::MovableEntity {
    public:
	explicit Animal(AnimalDefinition definition);
	Animal(AnimalDefinition definition, world::MapPosition position);

	[[nodiscard]] const AnimalDefinition &get_definition() const noexcept;
	[[nodiscard]] core::AnimalId get_species() const noexcept;
	[[nodiscard]] core::ItemId get_product_id() const noexcept;

	[[nodiscard]] bool requires_interaction() const noexcept;
	[[nodiscard]] std::uint32_t get_production_days() const noexcept;
	[[nodiscard]] std::uint32_t get_days_since_production() const noexcept;
	[[nodiscard]] std::uint32_t days_until_ready() const noexcept;
	[[nodiscard]] bool is_ready_to_milk() const noexcept;
	[[nodiscard]] std::uint32_t pending_products() const noexcept;

	// Acumulador de movimiento en unidades del mundo.
	[[nodiscard]] double get_move_accumulator() const noexcept;
	void set_move_accumulator(double value) noexcept;

	// Pausa restante (en segundos) antes de volver a moverse.
	[[nodiscard]] double get_pause_remaining() const noexcept;
	void set_pause_remaining(double value) noexcept;

	[[nodiscard]] bool advance_day() noexcept;
	[[nodiscard]] std::optional<core::ItemId> milk() noexcept;
	[[nodiscard]] std::uint32_t
	take_pending_products(std::uint32_t quantity) noexcept;

    private:
	AnimalDefinition definition_;
	std::uint32_t days_since_production_{ 0 };
	std::uint32_t pending_products_{ 0 };
	bool ready_to_milk_{ false };
	double move_accumulator_{ 0.0 };
	double pause_remaining_{ 0.0 };
};
} // namespace domain::animal

#endif // STARDEW_VALLEY_ANIMAL_H