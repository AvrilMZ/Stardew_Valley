//
// Enemigos que habitan las cavernas.
//

#ifndef STARDEW_VALLEY_ENEMY_H
#define STARDEW_VALLEY_ENEMY_H

#include <cstdint>
#include <optional>

#include "common/enemy_kind.h"
#include "common/flame_type.h"
#include "server/core/types.h"
#include "server/domain/capabilities/health.h"
#include "server/domain/capabilities/i_damageable.h"
#include "server/domain/enemy/enemy_stats.h"
#include "server/domain/world/movement/movable_entity.h"

namespace domain::enemy
{
using ::EnemyKind;
using ::FlameType;

/**
 * @brief Estado y ciclo de vida de un enemigo en el mundo.
 */
class Enemy : public world::MovableEntity, public capabilities::IDamageable {
    public:
	/**
	 * @brief Resultado de avanzar el tiempo de un enemigo.
	 */
	enum class TickResult : std::uint8_t {
		Active, // sigue vivo
		Waiting, // muerto, esperando una reaparición
		Revived // reapareció en este tick
	};

	Enemy(core::EnemyId id, EnemyKind kind, world::MapPosition position,
	      EnemyStats stats) noexcept;

	/**
	 * @brief Aplica daño y devuelve el daño efectivamente aplicado.
	 *
	 * @param amount Daño solicitado.
	 * @return Daño aplicado; cero si el enemigo está muerto.
	 */
	[[nodiscard]] std::int32_t
	take_damage(std::int32_t amount) noexcept override;

	/**
	 * @brief Obtiene el identificador del enemigo.
	 */
	[[nodiscard]] core::EnemyId get_id() const noexcept;

	/**
	 * @brief Obtiene el tipo de enemigo.
	 */
	[[nodiscard]] EnemyKind get_kind() const noexcept;

	/**
	 * @brief Obtiene la vida actual.
	 */
	[[nodiscard]] std::int32_t get_health() const noexcept;

	/**
	 * @brief Obtiene la vida máxima.
	 */
	[[nodiscard]] std::int32_t get_max_health() const noexcept;

	/**
	 * @brief Obtiene el daño de cada ataque.
	 */
	[[nodiscard]] std::int32_t get_damage() const noexcept;

	/**
	 * @brief Obtiene el multiplicador de velocidad.
	 */
	[[nodiscard]] double get_speed_multiplier() const noexcept;

	/**
	 * @brief Obtiene el tipo de llama.
	 */
	[[nodiscard]] FlameType get_flame() const noexcept;

	/**
	 * @brief Indica si el enemigo sigue vivo.
	 */
	[[nodiscard]] bool is_alive() const noexcept;

	/**
	 * @brief Indica si el enemigo está en frenesí.
	 */
	[[nodiscard]] bool is_frenzied() const noexcept;

	/**
	 * @brief Indica si la animación de daño está activa.
	 */
	[[nodiscard]] bool is_hurt() const noexcept;

	/**
	 * @brief Indica si la animación de ataque está activa.
	 */
	[[nodiscard]] bool is_attacking() const noexcept;

	/**
	 * @brief Indica si hay una reaparición pendiente.
	 */
	[[nodiscard]] bool is_revive_pending() const noexcept;

	/**
	 * @brief Obtiene el tile donde cayó la sangre que lo hace revivir.
	 */
	[[nodiscard]] math::Coordinate get_blood_tile() const noexcept;

	/**
	 * @brief Obtiene el identificador de la pareja vinculada, si existe.
	 */
	[[nodiscard]] const std::optional<core::EnemyId> &
	get_partner_id() const noexcept;

	/**
	 * @brief Obtiene el identificador del grupo, si pertenece a uno.
	 */
	[[nodiscard]] const std::optional<core::EnemyGroupId> &
	get_group_id() const noexcept;

	/**
	 * @brief Avanza los temporizadores del enemigo.
	 *
	 * @return Cómo quedó el enemigo tras el tick, para que el servicio
	 * pueda reaccionar a la reaparición sin consultar contadores internos.
	 */
	[[nodiscard]] TickResult tick(double seconds) noexcept;

	/**
	 * @brief Mata al enemigo y programa su reaparición.
	 *
	 * @param seconds Tiempo hasta revivir; cero espera un evento externo
	 * (por ejemplo, sangre de un jugador herido).
	 */
	void die(double seconds) noexcept;

	/**
	 * @brief Revive al enemigo con toda su vida.
	 */
	void revive() noexcept;

	/**
	 * @brief Programa la reaparición del enemigo muerto.
	 *
	 * @param seconds Cero o negativo revive inmediatamente.
	 * @param blood_tile Tile donde cayó la sangre que lo hace revivir.
	 */
	void revive_after(double seconds, math::Coordinate blood_tile) noexcept;

	/**
	 * @brief Marca un ataque para la animación del cliente.
	 */
	void start_attack() noexcept;

	/**
	 * @brief Aplica el frenesí al enemigo, aumentando sus estadísticas.
	 *
	 * @param speed_factor Multiplicador de velocidad.
	 * @param damage_factor Multiplicador de daño.
	 */
	void apply_frenzy(double speed_factor, double damage_factor) noexcept;

	/**
	 * @brief Vincula al enemigo con su pareja.
	 *
	 * @param partner_id Identificador de la pareja.
	 */
	void set_partner_id(std::optional<core::EnemyId> partner_id) noexcept;

	/**
	 * @brief Asigna el grupo al que pertenece el enemigo.
	 *
	 * @param group_id Identificador del grupo.
	 */
	void set_group_id(std::optional<core::EnemyGroupId> group_id) noexcept;

	Enemy(const Enemy &) = delete;
	Enemy &operator=(const Enemy &) = delete;

	Enemy(Enemy &&) noexcept = default;
	Enemy &operator=(Enemy &&) noexcept = default;

    private:
	core::EnemyId id_;
	EnemyKind kind_;
	capabilities::Health health_;
	std::int32_t damage_;
	double speed_multiplier_;
	FlameType flame_;
	bool alive_{ true };
	bool frenzied_{ false };
	double revive_remaining_{ 0.0 };
	math::Coordinate blood_tile_{};
	double hurt_remaining_{ 0.0 };
	double attack_remaining_{ 0.0 };
	std::optional<core::EnemyId> partner_id_{};
	std::optional<core::EnemyGroupId> group_id_{};
};
} // namespace domain::enemy

#endif // STARDEW_VALLEY_ENEMY_H
