//
// Definición de los sets del centro comunitario.
//

#ifndef STARDEW_VALLEY_COMMUNITY_SET_H
#define STARDEW_VALLEY_COMMUNITY_SET_H

#include <cstdint>
#include <string>
#include <vector>

#include "common/quality.h"
#include "server/core/types.h"

namespace domain::community
{
/**
 * @brief Naturaleza de un requisito de set.
 *
 * El tipo determina qué acción puede hacer avanzar el requisito y qué campo
 * de `Requirement` lleva el objetivo (`quantity` o `amount`).
 */
enum class RequirementKind : std::uint8_t {
	Item,
	DonateGold,
	KillEnemy,
	SurviveEnemy,
};

/**
 * @brief Condición extra que acota cómo se cumple un requisito de combate.
 */
enum class KillCondition : std::uint8_t {
	None,
	ConsecutiveRooms, // Esqueletos
	SamePair, // Vampiros
	SameGroup, // Orcos
	NoDamageInRoom, // Calaveras
};

/**
 * @brief Recompensa que entrega un set al reclamarse.
 *
 * Sólo se leen los campos que corresponden al `RewardKind` elegido.
 */
enum class RewardKind : std::uint8_t {
	Seeds,
	Gold,
	Animals,
	Stats,
	MarketBonus,
};

/**
 * @brief Requisito que debe cumplirse para completar un set.
 *
 * El significado de `quantity` y `amount` depende de `kind`:
 * - `Item`: usa `item_id`, `min_quality` y `quantity`.
 * - `DonateGold`: usa `amount`.
 * - `KillEnemy` y `SurviveEnemy`: usan `enemy_id`, `quantity` y `condition`.
 */
struct Requirement {
	RequirementKind kind{ RequirementKind::Item };

	core::ItemId item_id{};
	Quality min_quality{ Quality::BASE };
	std::int32_t quantity{ 0 };
	std::int32_t amount{ 0 };
	std::string enemy_id;
	KillCondition condition{ KillCondition::None };

	/**
	 * @brief Cantidad total que debe acumularse para completar el requisito.
	 */
	[[nodiscard]] std::int32_t target() const noexcept
	{
		if (kind == RequirementKind::DonateGold) {
			return amount;
		}
		return quantity;
	}
};

/**
 * @brief Animal que se entrega como parte de una recompensa.
 */
struct AnimalReward {
	core::AnimalId animal_id{};
	std::int32_t quantity{ 0 };
};

/**
 * @brief Recompensa asociada a un set.
 *
 * Es una estructura de datos común para todas las recompensas. Los campos no
 * usados por `kind` quedan con sus valores por defecto.
 */
struct Reward {
	RewardKind kind{ RewardKind::Gold };

	std::int32_t seeds_each{ 0 };
	std::vector<core::ItemId> seeds;

	std::int32_t amount{ 0 }; // Gold

	/**
	 * @brief Convierte en oro los animales que no caben en la granja.
	 */
	bool fallback_to_gold_if_at_cap{ false };
	std::vector<AnimalReward> animals;

	double health_pct{ 0.0 }; // Incremento de vida maxima
	double energy_pct{ 0.0 }; // Incremento de energia maxima

	double next_day_discount{ 0.0 };
	double next_day_sell_bonus{ 1.0 };
};

/**
 * @brief Set completo declarado en `data/game_data.toml`.
 */
struct CommunitySet {
	std::string id;
	std::string name;
	std::vector<Requirement> requirements;
	Reward reward;
};
} // namespace domain::community

#endif // STARDEW_VALLEY_COMMUNITY_SET_H
