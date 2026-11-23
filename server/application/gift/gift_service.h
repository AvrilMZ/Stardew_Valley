#ifndef SERVER_APPLICATION_GIFT_GIFT_SERVICE_H
#define SERVER_APPLICATION_GIFT_GIFT_SERVICE_H

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "server/core/types.h"

namespace application::gift
{

class GiftService {
    public:
	struct Offer {
		core::GiftId id{};
		core::PlayerId giver;
		core::PlayerId target;
		std::size_t slot{};
		core::ItemId item;
	};

	GiftService() = default;

	/**
	 * @brief Crea una oferta de regalo pendiente.
	 *
	 * @param giver Jugador que ofrece el regalo.
	 * @param target Jugador destinatario de la oferta.
	 * @param slot Slot del inventario del ofertante con el item seleccionado.
	 * @param item Item que se ofrece.
	 * @return Identificador único de la oferta creada.
	 */
	core::GiftId create_offer(core::PlayerId giver, core::PlayerId target,
				  std::size_t slot, const core::ItemId &item);

	/**
	 * @brief Obtiene una oferta pendiente sin consumirla.
	 *
	 * @param id Identificador de la oferta.
	 * @return La oferta si existe; std::nullopt en caso contrario.
	 */
	std::optional<Offer> get_offer(core::GiftId id) const;

	/**
	 * @brief Obtiene y elimina una oferta pendiente.
	 *
	 * @param id Identificador de la oferta.
	 * @return La oferta si existía; std::nullopt en caso contrario.
	 */
	std::optional<Offer> take_offer(core::GiftId id);

	/**
	 * @brief Cancela todas las ofertas en las que participa un jugador.
	 *
	 * @param player_id Jugador que se desconecta o cancela.
	 * @return Lista de destinatarios a notificar con GiftCancelled.
	 */
	std::vector<core::PlayerId> cancel_by_player(core::PlayerId player_id);

    private:
	core::GiftId next_id_{ 1 };
	std::unordered_map<core::GiftId, Offer> offers_;
};

} // namespace application::gift

#endif // SERVER_APPLICATION_GIFT_GIFT_SERVICE_H