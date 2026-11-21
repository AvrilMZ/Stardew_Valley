//
// Catálogo de animales declarados en el contenido del juego.
//

#ifndef STARDEW_VALLEY_ANIMAL_REGISTRY_H
#define STARDEW_VALLEY_ANIMAL_REGISTRY_H

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/application/item/item_registry.h"
#include "server/core/types.h"
#include "server/domain/animal/animal.h"
#include "server/domain/config/game_config.h"

namespace application::animal
{
class AnimalRegistry final {
    public:
	AnimalRegistry(std::vector<domain::animal::AnimalDefinition> animals,
		       const item::ItemRegistry &items,
		       const domain::config::GameConfig *config = nullptr);

	[[nodiscard]] const domain::animal::AnimalDefinition *
	find(const core::AnimalId &id) const noexcept;

	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_id(std::string_view id) const noexcept;

	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_item(const core::ItemId &item_id) const noexcept;

	[[nodiscard]] const domain::animal::AnimalDefinition *
	find_by_product(const core::ItemId &product_id) const noexcept;

	[[nodiscard]] const std::vector<domain::animal::AnimalDefinition> &
	all() const noexcept;

	[[nodiscard]] std::size_t size() const noexcept;

	AnimalRegistry(const AnimalRegistry &) = delete;
	AnimalRegistry &operator=(const AnimalRegistry &) = delete;

    private:
	std::vector<domain::animal::AnimalDefinition> animals_;
	std::unordered_map<core::AnimalId, std::size_t> index_by_species_;
	std::unordered_map<core::ItemId, std::size_t> index_by_item_;
	std::unordered_map<core::ItemId, std::size_t> index_by_product_;

	std::uint32_t
	resolve_production_days(const domain::animal::AnimalDefinition &animal,
				const domain::config::GameConfig *config);

	std::uint32_t
	resolve_max_per_farm(const domain::animal::AnimalDefinition &animal,
			     const domain::config::GameConfig *config);
};

} // namespace application::animal

#endif // STARDEW_VALLEY_ANIMAL_REGISTRY_H