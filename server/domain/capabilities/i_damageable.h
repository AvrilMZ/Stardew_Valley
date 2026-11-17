//
// Created by avril on 12/10/26.
//

#ifndef STARDEW_VALLEY_I_DAMAGEABLE_H
#define STARDEW_VALLEY_I_DAMAGEABLE_H

namespace domain::capabilities
{
class IDamageable {
    public:
	IDamageable() = default;
	virtual ~IDamageable() = default;

	/**
	 * @brief Applies damage to the entity.
	 *
	 * @param amount The amount of damage to apply.
	 */
	virtual void take_damage(int amount) = 0;

	/**
	 * @return The current health value.
	 */
	[[nodiscard]] virtual int get_health() const noexcept = 0;

	IDamageable(const IDamageable &) = delete;
	IDamageable &operator=(const IDamageable &) = delete;

	IDamageable(IDamageable &&) = default;
	IDamageable &operator=(IDamageable &&) = default;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_DAMAGEABLE_H
