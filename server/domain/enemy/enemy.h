//
// Enemigos que habitan las cavernas.
//

#ifndef STARDEW_VALLEY_ENEMY_H
#define STARDEW_VALLEY_ENEMY_H

#include <cstdint>
#include <optional>
#include <string_view>

#include "server/core/types.h"
#include "server/domain/capabilities/i_damageable.h"
#include "server/domain/world/map_position.h"

namespace domain::enemy
{
enum class EnemyKind : std::uint8_t {
	Skeleton,
	Orc,
	VampireFemale,
	VampireMale,
	Skull,
};

/**
 * @brief Tipo de llama que puede lanzar una calavera.
 */
enum class FlameType : std::uint8_t {
	None,
	Blue,
	Green,
};

class Enemy : public capabilities::IDamageable {
    public:
	core::EnemyId id{};
	EnemyKind kind{ EnemyKind::Skeleton };
	world::MapPosition position{};
	std::int32_t health{ 0 };
	std::int32_t max_health{ 0 };
	std::int32_t damage{ 0 };
	double speed_multiplier{ 1.0 };
	FlameType flame{ FlameType::None };
	bool alive{ true };
	bool frenzied{ false };
	double revive_remaining{ 0.0 };
	std::optional<core::EnemyId> partner_id{};
	std::optional<core::EnemyGroupId> group_id{};

	void take_damage(int amount) override;
	[[nodiscard]] int get_health() const noexcept override;

	/**
	 * @brief Identificador usado por la configuración para cada tipo de enemigo.
	 */
	[[nodiscard]] static std::string_view
	enemy_kind_id(EnemyKind kind) noexcept;

	/**
	 * @brief Indica si el enemigo es una vampira o un vampiro.
	 */
	[[nodiscard]] bool is_vampire() const noexcept;

	/**
	 * @brief Indica si el enemigo puede morir.
	 *
	 * Las calaveras no pueden ser asesinadas: el jugador debe huir.
	 */
	[[nodiscard]] bool can_be_killed() const noexcept;

	/**
	 * @brief Aplica daño al enemigo.
	 *
	 * @return `false` si el daño no tuvo efecto (enemigo muerto, cantidad no
	 * positiva o enemigo invulnerable).
	 */
	[[nodiscard]] bool apply_damage(std::int32_t amount) noexcept;

	/**
	 * @brief Marca al enemigo como muerto y programa su reaparición.
	 *
	 * @param seconds Tiempo hasta revivir; cero indica que espera un evento
	 * externo (por ejemplo, sangre de un jugador herido).
	 */
	void die(double seconds) noexcept;

	/**
	 * @brief Revive al enemigo con toda su vida.
	 */
	void revive() noexcept;
};
} // namespace domain::enemy

#endif // STARDEW_VALLEY_ENEMY_H
