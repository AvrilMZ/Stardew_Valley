#ifndef STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H
#define STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H

#include <iosfwd>
#include <string>
#include <vector>

#include "server/domain/community/community_center.h"

namespace application::community
{
class CommunityCenterStatusFormatter final {
    public:
	/**
	 * @brief Construye un resumen de texto de sets y requisitos.
	 *
	 * @param statuses Copia de los estados actuales del centro comunitario.
	 * @return Texto formateado con el progreso.
	 */
	[[nodiscard]] std::string
	format(const std::vector<domain::community::SetStatus> &statuses) const;

    private:
	/**
	 * @brief Obtiene la descripción textual de una condición de combate.
	 *
	 * @pre condition es un valor del enumerado KillCondition.
	 * @param condition Condición que se describirá.
	 * @return Descripción de la condición o texto vacío si no corresponde.
	 */
	[[nodiscard]] std::string
	condition_name(domain::community::KillCondition condition) const;

	/**
	 * @brief Escribe el encabezado y los requisitos de un set.
	 *
	 * @param text Flujo de salida.
	 * @param status Estado del set.
	 */
	void append_set(std::ostream &text,
			const domain::community::SetStatus &status) const;

	/**
	 * @brief Escribe una línea de requisito con su progreso.
	 *
	 * @param text Flujo de salida.
	 * @param requirement Estado del requisito.
	 */
	void append_requirement(
		std::ostream &text,
		const domain::community::RequirementStatus &requirement) const;
};
} // namespace application::community

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H
