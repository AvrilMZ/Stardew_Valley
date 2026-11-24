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
	 * @brief Aplica daño a la entidad.
	 *
	 * @param amount Cantidad solicitada de daño; los valores no positivos
	 * no producen efecto.
	 * @return Daño efectivamente aplicado (nunca negativo).
	 */
	virtual std::int32_t take_damage(std::int32_t amount) = 0;

	IDamageable(const IDamageable &) = delete;
	IDamageable &operator=(const IDamageable &) = delete;

	IDamageable(IDamageable &&) = default;
	IDamageable &operator=(IDamageable &&) = default;
};
} // namespace domain::capabilities

#endif //STARDEW_VALLEY_I_DAMAGEABLE_H
