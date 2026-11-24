//
// Vida de una entidad, con sus invariantes en un único lugar.
//

#ifndef STARDEW_VALLEY_HEALTH_H
#define STARDEW_VALLEY_HEALTH_H

#include <algorithm>
#include <cstdint>

namespace domain::capabilities
{
/**
 * @brief Value object que guarda la vida actual y máxima de una entidad.
 */
class Health {
    public:
	/**
	 * @brief Crea la vida recortando los valores a un rango válido.
	 *
	 * @param current Vida inicial.
	 * @param max Vida máxima; se fuerza a al menos uno.
	 */
	Health(std::int32_t current, std::int32_t max) noexcept;

	/**
	 * @brief Obtiene la vida actual.
	 */
	[[nodiscard]] std::int32_t current() const noexcept;

	/**
	 * @brief Obtiene la vida máxima.
	 */
	[[nodiscard]] std::int32_t max() const noexcept;

	/**
	 * @brief Indica si la vida llegó a cero.
	 */
	[[nodiscard]] bool is_empty() const noexcept;

	/**
	 * @brief Aplica daño sin bajar de cero.
	 *
	 * @param amount Daño solicitado.
	 * @return Daño efectivamente aplicado.
	 */
	[[nodiscard]] std::int32_t take_damage(std::int32_t amount) noexcept;

	/**
	 * @brief Restaura vida sin superar el máximo.
	 *
	 * @param amount Vida que se desea recuperar.
	 */
	void heal(std::int32_t amount) noexcept;

	/**
	 * @brief Llena la vida hasta el máximo.
	 */
	void refill() noexcept;

	/**
	 * @brief Cambia el máximo y recorta la vida actual al nuevo rango.
	 *
	 * @param max Nueva vida máxima.
	 */
	void set_max(std::int32_t max) noexcept;

	/**
	 * @brief Fija la vida actual, recortándola al rango válido.
	 *
	 * @param current Nueva vida actual.
	 */
	void set_current(std::int32_t current) noexcept;

    private:
	std::int32_t max_;
	std::int32_t current_;
};
} // namespace domain::capabilities

#endif // STARDEW_VALLEY_HEALTH_H
