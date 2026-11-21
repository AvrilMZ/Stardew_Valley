//
// Lógica de compra y venta con los vendedores del mercado.
//

#ifndef STARDEW_VALLEY_MARKET_SERVICE_H
#define STARDEW_VALLEY_MARKET_SERVICE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "server/application/community/i_market_bonus_receiver.h"
#include "server/application/market/trade_status.h"
#include "server/application/item/item_registry.h"
#include "server/application/player/player_manager.h"
#include "server/core/types.h"
#include "server/domain/config/game_config.h"
#include "server/domain/market/vendor.h"
#include "server/domain/world/map_position.h"
#include "server/domain/world/map_element.h"
#include "server/domain/world/world.h"
#include "server/application/animal/animal_service.h"

namespace application::market
{
/**
 * @brief Producto disponible en la tienda de un vendedor para el día actual.
 */
struct StockEntry {
	core::ItemId item_id{};
	std::int32_t buy_price{ 0 };
};

/**
 * @brief Resultado de una operación de compra o venta.
 */
struct TradeResult {
	TradeStatus status{ TradeStatus::ERROR };
	std::uint16_t quantity{ 0 };
	std::int32_t total{ 0 };
	bool animal{ false };
};

/**
 * @brief Servicio neutral que resuelve las compras y ventas del mercado.
 *
 * Los vendedores se cargan desde `GameData` y sus precios desde `GameConfig`.
 * Si el mundo contiene un NPC identificado con el vendedor, la operación
 * exige que el jugador esté cerca de él. Mientras el editor no exporte esa
 * posición, el comercio se permite sin comprobar proximidad.
 */
class MarketService final : public community::IMarketBonusReceiver {
    public:
	MarketService(player::PlayerManager &players,
		      const item::ItemRegistry &items,
		      const domain::config::GameConfig *config,
		      std::vector<domain::market::Vendor> vendors,
		      domain::world::World *world = nullptr);

	/**
	 * @brief Actualiza el día usado para rotar los catálogos diarios.
	 */
	void set_day(std::uint32_t day) noexcept;

	[[nodiscard]] std::uint32_t get_day() const noexcept;

	/**
	 * @brief Programa el bonus de mercado para el día siguiente.
	 *
	 * El descuento se aplica al precio de compra y el bonus multiplica el
	 * precio de venta. El bonus se activa cuando el reloj cambia al día
	 * programado y dura únicamente ese día.
	 */
	void apply_next_day_bonus(double discount, double sell_bonus) override;

	/**
	 * @brief Descuento de compra vigente para el día actual.
	 *
	 * @return Fracción en [0, 1); 0 si no hay bonus activo.
	 */
	[[nodiscard]] double current_buy_discount() const noexcept;

	/**
	 * @brief Multiplicador de venta vigente para el día actual.
	 *
	 * @return 1 si no hay bonus activo.
	 */
	[[nodiscard]] double current_sell_bonus() const noexcept;

	/**
	 * @brief Obtiene los vendedores cargados.
	 */
	[[nodiscard]] const std::vector<domain::market::Vendor> &
	vendors() const noexcept;

	/**
	 * @brief Busca un vendedor por su identificador.
	 *
	 * @return Puntero al vendedor o nullptr si no existe.
	 */
	[[nodiscard]] const domain::market::Vendor *
	find_vendor(std::string_view vendor_id) const noexcept;

	/**
	 * @brief Obtiene el catálogo de venta del vendedor para el día actual.
	 *
	 * Incluye el precio de compra configurado para cada producto. Los
	 * productos sin precio se listan con precio cero para que el cliente
	 * pueda distinguirlos, pero no pueden comprarse.
	 */
	[[nodiscard]] std::vector<StockEntry>
	stock(std::string_view vendor_id) const;

	/**
	 * @brief Indica si el jugador está lo suficientemente cerca del vendedor
	 * para comerciar con él.
	 */
	[[nodiscard]] bool can_trade(core::PlayerId player_id,
				     std::string_view vendor_id) const;

	/**
	 * @brief Busca la posición del NPC asociado a un vendedor en el mundo.
	 *
	 * @return La posición del NPC o std::nullopt si el vendedor no existe o
	 * todavía no tiene una entidad en el mapa.
	 */
	[[nodiscard]] std::optional<domain::world::MapPosition>
	vendor_position(std::string_view vendor_id) const;

	/**
	 * @brief Conecta el servicio de animales de granja.
	 *
	 * Cuando está conectado, comprar un animal crea una instancia en la
	 * granja del jugador en lugar de agregar el item al inventario.
	 */
	void set_animal_service(animal::AnimalService *animals) noexcept;

	/**
	 * @brief Compra unidades de un producto al vendedor.
	 *
	 * Valida la cantidad, el oro del jugador, el espacio del inventario y,
	 * si el NPC existe en el mapa, la proximidad al vendedor. Los productos
	 * comprados se agregan con calidad base.
	 */
	[[nodiscard]] TradeResult buy(core::PlayerId player_id,
				      std::string_view vendor_id,
				      const core::ItemId &item_id,
				      std::uint16_t quantity = 1);

	/**
	 * @brief Vende unidades de un ítem del inventario al vendedor.
	 *
	 * El precio unitario se ajusta según la calidad del ítem. El vendedor
	 * debe comprar el item y, si su NPC existe en el mapa, el jugador debe
	 * estar cerca de él.
	 */
	[[nodiscard]] TradeResult sell(core::PlayerId player_id,
				       std::string_view vendor_id,
				       const core::ItemId &item_id,
				       Quality quality,
				       std::uint16_t quantity = 1);

	/**
	 * @brief Actualiza el map de relaciones comerciales, estableciendo la
	 * conexión entre el jugador de id recibido con el comerciante elegido.
	 * 
	 * Si el jugador ya está en el listado, se actualiza el id del vendedor
	 * asociado. Caso contrario, se agrega una nueva entrada al diccionario.
	 */
	bool start_talking(core::PlayerId player_id,
			   const std::string_view &vendor_id);

	/**
	 * @brief Devuelve el id del vendedor con el que está hablando el jugador.
	 * Si no está hablando con nadie, se devuelve un nullopt.
	 */
	[[nodiscard]] std::optional<std::string>
	talking_to(core::PlayerId player_id) const;

	MarketService(const MarketService &) = delete;
	MarketService &operator=(const MarketService &) = delete;

    private:
	struct VendorLocation {
		core::MapId map_id;
		math::Coordinate position;
	};

	struct DayBonus {
		std::uint32_t day{ 0 };
		double discount{ 0.0 };
		double sell_bonus{ 1.0 };
	};

	player::PlayerManager &players_;
	int action_energy_cost_{ 5 };
	const item::ItemRegistry &items_;
	std::vector<domain::market::Vendor> vendors_;
	std::unordered_map<core::PlayerId, std::string> trade_connections_;
	domain::world::World *world_;
	animal::AnimalService *animals_{ nullptr };
	domain::config::GameConfig::Prices prices_;
	std::unordered_map<std::string, double> quality_multipliers_;
	std::uint32_t day_{ 1 };
	std::size_t catalog_size_{ 7 };
	std::optional<DayBonus> scheduled_bonus_;
	std::optional<DayBonus> active_bonus_;

	[[nodiscard]] std::int32_t
	effective_buy_price(std::int32_t base_price) const noexcept;

	[[nodiscard]] std::int32_t
	effective_sell_price(std::int32_t base_price) const noexcept;

	[[nodiscard]] const domain::config::PriceTable *
	price_table_for(const domain::item::Item &item) const noexcept;

	[[nodiscard]] std::optional<domain::config::ProductPrice>
	price_for(const domain::item::Item &item) const;

	[[nodiscard]] std::optional<VendorLocation>
	locate_vendor(const domain::market::Vendor &vendor) const;

	[[nodiscard]] bool
	is_near_vendor(const domain::player::Player &player,
		       const domain::market::Vendor &vendor) const;

	[[nodiscard]] static bool
	element_matches_vendor(const domain::world::MapElement &element,
			       const domain::market::Vendor &vendor);
};
} // namespace application::market

#endif // STARDEW_VALLEY_MARKET_SERVICE_H
