//
// Enemigos que habitan las cavernas.
//

#ifndef STARDEW_VALLEY_ENEMY_H
#define STARDEW_VALLEY_ENEMY_H

#include <cstdint>
#include <optional>
#include <string_view>

#include "common/enemy_kind.h"
#include "common/flame_type.h"
#include "server/core/types.h"
#include "server/domain/capabilities/i_damageable.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/movement/movable_entity.h"

namespace domain::enemy
{

using ::EnemyKind;
using ::FlameType;

class Enemy : public world::MovableEntity, public capabilities::IDamageable {
    public:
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

	/**
	 * @brief Obtiene el identificador del enemigo.
	 */
	[[nodiscard]] core::EnemyId get_id() const noexcept;

	/**
	 * @brief Establece el identificador del enemigo.
	 */
	void set_id(core::EnemyId id) noexcept;

	/**
	 * @brief Obtiene el tipo de enemigo.
	 */
	[[nodiscard]] EnemyKind get_kind() const noexcept;

	/**
	 * @brief Establece el tipo de enemigo.
	 */
	void set_kind(EnemyKind kind) noexcept;

	/**
	 * @brief Obtiene la vida máxima del enemigo.
	 */
	[[nodiscard]] std::int32_t get_max_health() const noexcept;

	/**
	 * @brief Establece la vida máxima del enemigo.
	 */
	void set_max_health(std::int32_t max_health) noexcept;

	/**
	 * @brief Establece la vida actual del enemigo.
	 */
	void set_health(std::int32_t health) noexcept;

	/**
	 * @brief Obtiene el daño que inflige el enemigo.
	 */
	[[nodiscard]] std::int32_t get_damage() const noexcept;

	/**
	 * @brief Establece el daño que inflige el enemigo.
	 */
	void set_damage(std::int32_t damage) noexcept;

	/**
	 * @brief Obtiene el multiplicador de velocidad del enemigo.
	 */
	[[nodiscard]] double get_speed_multiplier() const noexcept;

	/**
	 * @brief Establece el multiplicador de velocidad del enemigo.
	 */
	void set_speed_multiplier(double speed_multiplier) noexcept;

	/**
	 * @brief Obtiene el tipo de llama del enemigo.
	 */
	[[nodiscard]] FlameType get_flame() const noexcept;

	/**
	 * @brief Establece el tipo de llama del enemigo.
	 */
	void set_flame(FlameType flame) noexcept;

	/**
	 * @brief Indica si el enemigo está vivo.
	 */
	[[nodiscard]] bool is_alive() const noexcept;

	/**
	 * @brief Establece si el enemigo está vivo.
	 */
	void set_alive(bool alive) noexcept;

	/**
	 * @brief Indica si el enemigo está en frenesí.
	 */
	[[nodiscard]] bool is_frenzied() const noexcept;

	/**
	 * @brief Establece si el enemigo está en frenesí.
	 */
	void set_frenzied(bool frenzied) noexcept;

	/**
	 * @brief Obtiene el tiempo restante para revivir.
	 */
	[[nodiscard]] double get_revive_remaining() const noexcept;

	/**
	 * @brief Establece el tiempo restante para revivir.
	 */
	void set_revive_remaining(double seconds) noexcept;

	/**
	 * @brief Obtiene el tiempo restante de la animación de daño.
	 */
	[[nodiscard]] double get_hurt_remaining() const noexcept;

	/**
	 * @brief Establece el tiempo restante de la animación de daño.
	 */
	void set_hurt_remaining(const double seconds) noexcept;

	/**
	 * @brief Obtiene el tiempo restante de la animación de ataque.
	 */
	[[nodiscard]] double get_attack_remaining() const noexcept;

	/**
	 * @brief Establece el tiempo restante de la animación de ataque.
	 */
	void set_attack_remaining(const double seconds) noexcept;

	/**
	 * @brief Marca que el enemigo acaba de atacar, para que el cliente
	 * muestre la animación de ataque.
	 */
	void start_attack() noexcept;

	/**
	 * @brief Obtiene el identificador del compañero vinculado.
	 */
	[[nodiscard]] const std::optional<core::EnemyId> &
	get_partner_id() const noexcept;

	/**
	 * @brief Establece el identificador del compañero vinculado.
	 */
	void set_partner_id(std::optional<core::EnemyId> partner_id) noexcept;

	/**
	 * @brief Obtiene el identificador del grupo al que pertenece.
	 */
	[[nodiscard]] const std::optional<core::EnemyGroupId> &
	get_group_id() const noexcept;

	/**
	 * @brief Establece el identificador del grupo al que pertenece.
	 */
	void set_group_id(std::optional<core::EnemyGroupId> group_id) noexcept;

	Enemy() noexcept = default;
	~Enemy() override = default;
	Enemy(Enemy &&) noexcept = default;
	Enemy &operator=(Enemy &&) noexcept = default;
	Enemy(const Enemy &) = delete;
	Enemy &operator=(const Enemy &) = delete;

    private:
	core::EnemyId id_{};
	EnemyKind kind_{ EnemyKind::Skeleton };
	std::int32_t health_{ 0 };
	std::int32_t max_health_{ 0 };
	std::int32_t damage_{ 0 };
	double speed_multiplier_{ 1.0 };
	FlameType flame_{ FlameType::None };
	bool alive_{ true };
	bool frenzied_{ false };
	double revive_remaining_{ 0.0 };
	double hurt_remaining_{ 0.0 };
	double attack_remaining_{ 0.0 };
	std::optional<core::EnemyId> partner_id_{};
	std::optional<core::EnemyGroupId> group_id_{};
};

} // namespace domain::enemy

#endif // STARDEW_VALLEY_ENEMY_H
