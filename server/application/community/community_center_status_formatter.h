#ifndef STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H
#define STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H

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
};
} // namespace application::community

#endif // STARDEW_VALLEY_COMMUNITY_CENTER_STATUS_FORMATTER_H
