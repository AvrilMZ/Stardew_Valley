//
// Created by avril on 2/11/26.
//

#ifndef STARDEW_VALLEY_CROP_H
#define STARDEW_VALLEY_CROP_H

#include "common/quality.h"
#include "server/core/types.h"

#include <cstdint>
#include <optional>
#include <string>

namespace domain::farming
{
struct HarvestResult {
	core::ItemId product_id{};
	std::uint16_t quantity{ 0 };
	Quality quality{ Quality::BASE };

	/**
	 * @brief Indica si el cultivo puede volver a producir después de ser
	 * cosechado.
	 */
	bool regenerates{ false };

	/**
	 * @brief Precio de venta configurado para una unidad, sin calidad.
	 */
	std::int32_t base_price{ 0 };

	/**
	 * @brief Multiplicador de calidad aplicado al precio base.
	 */
	double quality_multiplier{ 1.0 };

	/**
	 * @brief Precio de venta por unidad luego de aplicar la calidad.
	 *
	 * Se calcula como `base_price * quality_multiplier`.
	 */
	std::int32_t unit_price{ 0 };

	/**
	 * @brief Precio total de la cosecha (`unit_price * quantity`).
	 */
	std::int32_t total_price{ 0 };

	friend bool operator==(const HarvestResult &,
			       const HarvestResult &) = default;
};

struct CropDefinition {
	std::string id;
	core::ItemId seed_id{};
	core::ItemId product_id{};
	std::int32_t growth_days{ 0 };
	std::int32_t waterings_per_day{ 0 };
	std::int32_t regrow_days{ 0 };
	std::int32_t regrow_yield{ 0 };
	bool tolerates_skipped_watering{ false };
	std::string notes;
};

/**
 * @brief Estado de un cultivo que cambia durante el juego.
 *
 * Se usa para restaurar un cultivo guardado: la definición sale de
 * la configuración; y estos valores, del archivo de la partida.
 */

struct CropState {
	std::int32_t growth_days_done{ 0 };
	std::int32_t cycle_days{ 0 };
	std::int32_t watered_days{ 0 };
	std::int32_t days_ready{ 0 };
	bool regrowing{ false };
	bool harvested{ false };
};

/**
 * @brief Representa una instancia de un cultivo dentro del mundo.
 *
 * Lógica de crecimiento:
 * - Cada cambio de día cuenta como un día de crecimiento si el cultivo recibió
 *   todos los riegos requeridos.
 * - Si la definición tolera saltear riego, alcanza con al menos un riego para
 *   crecer ese día. Esa tolerancia reduce la calidad porque el puntaje de
 *   riego sólo cuenta los días con riego completo.
 * - Un cultivo listo deja de necesitar agua; los días que pasa sin cosecharse
 *   bajan la calidad de la próxima cosecha.
 */
class Crop {
    public:
	explicit Crop(CropDefinition definition);

	/**
	 * @brief Crea un cultivo con un estado guardado.
	 *
	 * Se usa al cargar una partida: la definición sale de la configuración;
	 * y el estado, del archivo de la partida. Los riegos del día arrancan
	 * en cero porque se guarda al terminar el día.
	 */
	Crop(CropDefinition definition, const CropState &state);

	[[nodiscard]] const CropDefinition &get_definition() const noexcept;
	[[nodiscard]] const core::ItemId &get_product_id() const noexcept;
	[[nodiscard]] std::int32_t get_waterings_today() const noexcept;
	[[nodiscard]] std::int32_t get_waterings_per_day() const noexcept;
	[[nodiscard]] std::int32_t get_growth_days_done() const noexcept;
	[[nodiscard]] std::int32_t get_growth_days_required() const noexcept;
	[[nodiscard]] std::int32_t get_cycle_days() const noexcept;
	[[nodiscard]] std::int32_t get_watered_days() const noexcept;
	[[nodiscard]] std::int32_t get_days_ready() const noexcept;

	/**
	 * @brief Aplica un riego al cultivo durante el día actual.
	 *
	 * Incrementa la cantidad de riegos recibidos, siempre que el cultivo
	 * todavía necesite agua y no haya alcanzado su madurez.
	 *
	 * @return true si el riego fue aplicado, false si el cultivo ya fue
	 *         cosechado, está listo o recibió todos los riegos requeridos.
	 */
	[[nodiscard]] bool water() noexcept;

	/**
	 * @brief Comprueba si el cultivo recibió todos los riegos requeridos.
	 *
	 * @return true si recibió todos los riegos necesarios durante
	 *         el día actual, false en caso contrario.
	 */
	[[nodiscard]] bool is_watered_today() const noexcept;

	/**
	 * @brief Comprueba si el cultivo todavía necesita agua.
	 *
	 * Un cultivo no necesita agua si ya fue cosechado, alcanzó su madurez
	 * o recibió todos los riegos requeridos durante el día actual.
	 *
	 * @return true si todavía necesita agua, false en caso contrario.
	 */
	[[nodiscard]] bool needs_water() const noexcept;

	/**
	 * @brief Finaliza el día actual y actualiza el crecimiento del cultivo.
	 *
	 * Evalúa los riegos recibidos durante el día para determinar si el
	 * cultivo puede avanzar en su crecimiento.
	 *
	 * Si recibió todos los riegos requeridos, registra un día de riego
	 * completo. Si la definición permite omitir riegos, puede crecer
	 * con al menos un riego, aunque ese día no contará como completo
	 * para el cálculo de calidad.
	 *
	 * Si el cultivo ya está listo, incrementa los días que permanece
	 * sin cosechar. Al finalizar la actualización, reinicia los riegos
	 * del día.
	 *
	 * Debe ejecutarse una vez por cada cambio de día.
	 */
	void advance_day() noexcept;

	/**
	 * @brief Comprueba si el cultivo alcanzó su madurez.
	 *
	 * @return true si completó los días de crecimiento requeridos y todavía
	 * no fue cosechado.
	 */
	[[nodiscard]] bool is_ready() const noexcept;

	/**
	 * @brief Comprueba si el cultivo se encuentra en un ciclo de rebrote.
	 *
	 * @return true si el cultivo ya fue cosechado anteriormente y está
	 * creciendo nuevamente.
	 */
	[[nodiscard]] bool is_regrowing() const noexcept;

	/**
	 * @brief Comprueba si el cultivo fue cosechado definitivamente.
	 *
	 * @return true si el cultivo fue cosechado y no permite rebrote.
	 */
	[[nodiscard]] bool was_harvested() const noexcept;

	/**
	 * @brief Calcula la etapa visual actual del cultivo.
	 *
	 * Distribuye el crecimiento en cinco etapas, numeradas de 0 a 4.
	 * La etapa 4 representa un cultivo completamente maduro.
	 *
	 * @return Etapa visual actual del cultivo.
	 */
	[[nodiscard]] std::uint8_t stage() const noexcept;

	/**
	 * @brief Comprueba si el cultivo puede ser cosechado.
	 *
	 * @return true si el cultivo alcanzó su madurez y todavía no fue
	 * cosechado, false en caso contrario.
	 */
	[[nodiscard]] bool can_harvest() const noexcept;

	/**
	 * @brief Calcula el resultado de una cosecha sin modificar el cultivo.
	 *
	 * Determina el producto, la cantidad y la calidad que se obtendrían
	 * al cosechar, teniendo en cuenta el historial de riego, los días
	 * que permaneció listo y el valor de suerte proporcionado.
	 *
	 * @param luck Valor de suerte entre 0 y 1 utilizado para calcular la
	 * calidad del producto.
	 * @return Resultado estimado de la cosecha, o std::nullopt si el
	 * cultivo no está listo para cosecharse.
	 */
	[[nodiscard]] std::optional<HarvestResult>
	preview_harvest(double luck) const noexcept;

	/**
	 * @brief Cosecha el cultivo y actualiza su estado interno.
	 *
	 * Calcula el resultado de la cosecha y, si el cultivo permite rebrote,
	 * reinicia sus estadísticas de crecimiento para comenzar un nuevo ciclo.
	 * De lo contrario, marca el cultivo como cosechado definitivamente.
	 *
	 * @param luck Valor de suerte entre 0 y 1 utilizado para calcular la
	 * calidad del producto.
	 * @return Resultado de la cosecha, o std::nullopt si el cultivo no
	 * está listo para cosecharse.
	 */
	[[nodiscard]] std::optional<HarvestResult>
	harvest(double luck) noexcept;

    private:
	CropDefinition definition_;
	std::int32_t growth_days_done_{ 0 };
	std::int32_t growth_target_{ 0 };
	std::int32_t waterings_today_{ 0 };
	std::int32_t cycle_days_{ 0 };
	std::int32_t watered_days_{ 0 };
	std::int32_t days_ready_{ 0 };
	bool regrowing_{ false };
	bool harvested_{ false };

	/**
	 * @brief Calcula el puntaje de riego del ciclo actual.
	 *
	 * Relaciona los días con riego completo con la cantidad total de días
	 * transcurridos en el ciclo.
	 *
	 * @return Puntaje normalizado entre 0 y 1.
	 */
	[[nodiscard]] double watering_score() const noexcept;

	/**
	 * @brief Calcula el puntaje de velocidad de cosecha.
	 *
	 * Reduce el puntaje según la cantidad de días que el cultivo permaneció
	 * listo sin ser cosechado.
	 *
	 * @return Puntaje normalizado entre 0 y 1.
	 */
	[[nodiscard]] double harvest_speed_score() const noexcept;

	/**
	 * @brief Determina la calidad del producto obtenido en la cosecha.
	 *
	 * Combina los puntajes de riego, velocidad de cosecha y suerte para
	 * obtener la calidad final del producto.
	 *
	 * @param luck Valor de suerte entre 0 y 1.
	 * @return Calidad calculada para la cosecha.
	 */
	[[nodiscard]] Quality quality_with_luck(double luck) const noexcept;
};
} // namespace domain::farming

#endif // STARDEW_VALLEY_CROP_H
