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
#include "../../domain/world/map/map_element.h"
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
 * Las operaciones exigen que el jugador esté cerca del NPC identificado con
 * el vendedor.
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
	 *
	 * @pre day puede ser cero; en ese caso se normaliza al día uno.
	 * @param day Nuevo día del juego.
	 * @return No devuelve valor.
	 */
	void set_day(std::uint32_t day) noexcept;

	/**
	 * @brief Obtiene el día actual del mercado.
	 *
	 * @return Día actual normalizado.
	 */
	[[nodiscard]] std::uint32_t get_day() const noexcept;

	/**
	 * @brief Programa la bonificación del mercado para el día siguiente.
	 *
	 * @pre discount debe estar en [0, 1) y sell_bonus debe ser positivo.
	 * @param discount Fracción descontada del precio de compra.
	 * @param sell_bonus Multiplicador del precio de venta.
	 * @return No devuelve valor; parámetros inválidos no alteran la bonificación.
	 */
	void apply_next_day_bonus(double discount, double sell_bonus) override;

	/**
	 * @brief Obtiene el descuento de compra del día actual.
	 *
	 * @return Fracción en [0, 1); 0 si no hay bonificación activa.
	 */
	[[nodiscard]] double current_buy_discount() const noexcept;

	/**
	 * @brief Obtiene el multiplicador de venta del día actual.
	 *
	 * @return Multiplicador de venta; 1 si no hay bonificación activa.
	 */
	[[nodiscard]] double current_sell_bonus() const noexcept;

	/**
	 * @brief Obtiene los vendedores cargados.
	 *
	 * @return Referencia constante al catálogo de vendedores.
	 */
	[[nodiscard]] const std::vector<domain::market::Vendor> &
	vendors() const noexcept;

	/**
	 * @brief Busca un vendedor por su identificador.
	 *
	 * @param vendor_id Identificador que se busca.
	 * @return Puntero al vendedor o nullptr si no existe.
	 */
	[[nodiscard]] const domain::market::Vendor *
	find_vendor(std::string_view vendor_id) const noexcept;

	/**
	 * @brief Obtiene el catálogo de venta del vendedor para el día actual.
	 *
	 * @param vendor_id Identificador del vendedor.
	 * @return Catálogo rotativo con el precio de compra o cero si no está definido.
	 */
	[[nodiscard]] std::vector<StockEntry>
	stock(std::string_view vendor_id) const;

	/**
	 * @brief Indica si el jugador está lo bastante cerca para comerciar.
	 *
	 * @param player_id Jugador que se consulta.
	 * @param vendor_id Identificador del vendedor.
	 * @return true si el jugador y vendedor existen y están al alcance.
	 */
	[[nodiscard]] bool can_trade(core::PlayerId player_id,
				     std::string_view vendor_id) const;

	/**
	 * @brief Busca la posición del NPC asociado a un vendedor.
	 *
	 * @param vendor_id Identificador del vendedor.
	 * @return Posición del NPC o std::nullopt si no existe en el mundo.
	 */
	[[nodiscard]] std::optional<domain::world::MapPosition>
	vendor_position(std::string_view vendor_id) const;

	/**
	 * @brief Conecta el servicio de animales de granja.
	 *
	 * @param animals Servicio usado para transacciones de animales.
	 * @return No devuelve valor.
	 */
	void set_animal_service(animal::AnimalService *animals) noexcept;

	/**
	 * @brief Compra unidades de un producto al vendedor.
	 *
	 * @param player_id Comprador.
	 * @param vendor_id Vendedor al que se compra.
	 * @param item_id Producto solicitado.
	 * @param quantity Cantidad a comprar.
	 * @return Resultado de la transacción, cantidad y total cobrado.
	 */
	[[nodiscard]] TradeResult buy(core::PlayerId player_id,
				      std::string_view vendor_id,
				      const core::ItemId &item_id,
				      std::uint16_t quantity = 1);

	/**
	 * @brief Vende unidades de un ítem al vendedor.
	 *
	 * @param player_id Vendedor jugador.
	 * @param vendor_id Comprador NPC.
	 * @param item_id Ítem que se ofrece.
	 * @param quality Calidad solicitada para el ítem.
	 * @param quantity Cantidad a vender.
	 * @return Resultado de la transacción, cantidad y total recibido.
	 */
	[[nodiscard]] TradeResult sell(core::PlayerId player_id,
				       std::string_view vendor_id,
				       const core::ItemId &item_id,
				       Quality quality,
				       std::uint16_t quantity = 1);

	/**
	 * @brief Establece el vendedor con el que conversa el jugador.
	 *
	 * @pre Si el jugador existe, debe poder pagar el costo de acción (energia).
	 * @param player_id Jugador que inicia la conversación.
	 * @param vendor_id Vendedor asociado.
	 * @return true si se registró la conversación.
	 */
	bool start_talking(core::PlayerId player_id,
			   const std::string_view &vendor_id);

	/**
	 * @brief Devuelve el vendedor con el que habla el jugador.
	 *
	 * @param player_id Jugador cuya conversación se consulta.
	 * @return Identificador del vendedor o std::nullopt si no conversa.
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
	double interaction_radius_{ 2.5 };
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

	/**
	 * @brief Aplica la bonificación de compra vigente al precio base.
	 *
	 * @pre base_price es un precio configurado no negativo.
	 * @param base_price Precio antes del descuento diario.
	 * @return Precio efectivo redondeado y no negativo.
	 */
	[[nodiscard]] std::int32_t
	effective_buy_price(std::int32_t base_price) const noexcept;

	/**
	 * @brief Aplica la bonificación de venta vigente al precio base.
	 *
	 * @pre base_price es un precio configurado no negativo.
	 * @param base_price Precio antes de la bonificación diaria.
	 * @return Precio efectivo redondeado y no negativo.
	 */
	[[nodiscard]] std::int32_t
	effective_sell_price(std::int32_t base_price) const noexcept;

	/**
	 * @brief Selecciona la tabla de precios de la categoría del ítem.
	 *
	 * @param item Ítem cuya categoría determina la tabla.
	 * @return Tabla de precios o nullptr para categorías no admitidas.
	 */
	[[nodiscard]] const domain::config::GameConfig::PriceTable *
	price_table_for(const domain::item::Item &item) const noexcept;

	/**
	 * @brief Busca los precios configurados para un ítem.
	 *
	 * @param item Ítem cuyo identificador se busca.
	 * @return Precios configurados o std::nullopt si no están disponibles.
	 */
	[[nodiscard]] std::optional<domain::config::ProductPrice>
	price_for(const domain::item::Item &item) const;

	/**
	 * @brief Localiza el NPC correspondiente a un vendedor.
	 *
	 * @param vendor Vendedor cuyo NPC se busca.
	 * @return Ubicación o std::nullopt si no está en el mundo.
	 */
	[[nodiscard]] std::optional<VendorLocation>
	locate_vendor(const domain::market::Vendor &vendor) const;

	/**
	 * @brief Comprueba si un jugador puede interactuar con un vendedor.
	 *
	 * @param player Jugador que se comprobará.
	 * @param vendor Vendedor que se comprobará.
	 * @return true si está en el mismo mapa y dentro del radio del NPC;
	 * false si no hay NPC o está lejos.
	 */
	[[nodiscard]] bool
	is_near_vendor(const domain::player::Player &player,
		       const domain::market::Vendor &vendor) const;

	/**
	 * @brief Compara un NPC del mapa con el identificador de un vendedor.
	 *
	 * @param element Elemento del mapa que se inspeccionará.
	 * @param vendor Vendedor candidato.
	 * @return true si el identificador del NPC coincide.
	 */
	[[nodiscard]] bool
	element_matches_vendor(const domain::world::MapElement &element,
			       const domain::market::Vendor &vendor) const;

	/**
	 * @brief Indica si el vendedor tiene el item en su stock del día actual.
	 *
	 * @param vendor Vendedor a consultar.
	 * @param item_id Item a comprobar.
	 * @return true si hay stock del item ese dia.
	 */
	bool vendor_has_in_stock(const domain::market::Vendor &vendor,
				 const core::ItemId &item_id) const;

	/**
	 * @brief Calcula el precio unitario efectivo de compra.
	 *
	 * @param item Item cuyo precio base se consulta.
	 * @return Precio unitario > 0, o std::nullopt si no hay precio base,
	 * el precio base no es positivo, o `effective_buy_price` da <= 0.
	 */
	std::optional<std::int32_t>
	compute_buy_unit_price(const domain::item::Item &item) const;

	/**
	 * @brief Compra animales, validando cupo y acreditándolos en `animals_`.
	 *
	 * @param player_id Jugador que compra.
	 * @param player Referencia al jugador.
	 * @param item_id Item de categoría Animal; debe existir en `items_`.
	 * @param quantity Unidades a comprar.
	 * @param total Costo total ya calculado (unit_price * quantity).
	 * @return TradeResult con OK y oro descontado, o el motivo de rechazo.
	 */
	TradeResult buy_animal(core::PlayerId player_id,
			       domain::player::Player &player,
			       const core::ItemId &item_id,
			       std::uint16_t quantity, std::int64_t total);

	/**
	 * @brief Compra items, validando espacio y añadiéndolos al inventario.
	 *
	 * @param player Jugador que compra.
	 * @param item Item a comprar.
	 * @param quantity Unidades a comprar.
	 * @param total Costo total (unit_price * quantity).
	 * @return TradeResult con OK y oro descontado, o el motivo de rechazo.
	 */
	TradeResult buy_inventory_item(domain::player::Player &player,
				       const domain::item::Item &item,
				       std::uint16_t quantity,
				       std::int64_t total);

	/**
	 * @brief Descuenta el oro y construye el TradeResult OK.
	 *
	 * @param player Jugador que paga.
	 * @param quantity Unidades compradas.
	 * @param total Costo total.
	 * @param is_animal Marca el flag `animal` del TradeResult.
	 * @return TradeResult con status OK, `quantity`, `total` y `animal`.
	 */
	TradeResult finalize_purchase(domain::player::Player &player,
				      std::uint16_t quantity,
				      std::int64_t total, bool is_animal);

	/**
	 * @brief Indica si el item debe venderse por el flujo de animales.
	 *
	 * @param item_id Item a comprobar.
	 * @return true si `animals_` está disponible y el item existe con
	 * categoría Animal.
	 */
	bool is_animal_item(const core::ItemId &item_id) const;

	/**
	 * @brief Vende animales propiedad del jugador, descontándolos de `animals_`.
	 *
	 * @param player_id Jugador que vende.
	 * @param player Referencia al jugador (ya validado como existente).
	 * @param vendor Vendedor (ya validado como existente y cercano).
	 * @param item_id Item de categoría Animal; debe existir en `items_`.
	 * @param quality Calidad aplicada al precio.
	 * @param quantity Unidades a vender; el jugador debe tener al menos esa cantidad.
	 * @return TradeResult con OK y oro acreditado, o el motivo de rechazo.
	 */
	TradeResult sell_animal(core::PlayerId player_id,
				domain::player::Player &player,
				const domain::market::Vendor &vendor,
				const core::ItemId &item_id, Quality quality,
				std::uint16_t quantity);

	/**
	 * @brief Vende items del inventario del jugador, descontándolos del slot.
	 *
	 * @param player Jugador que vende.
	 * @param vendor Vendedor (ya validado como existente y cercano).
	 * @param item_id Item a buscar en el inventario.
	 * @param quality Calidad del slot a vender.
	 * @param quantity Unidades a vender.
	 * @return TradeResult con OK y oro acreditado, o el motivo de rechazo.
	 */
	TradeResult sell_inventory_item(domain::player::Player &player,
					const domain::market::Vendor &vendor,
					const core::ItemId &item_id,
					Quality quality,
					std::uint16_t quantity);

	/**
	 * @brief Calcula el precio unitario efectivo de venta.
	 *
	 * @param item Item cuyo precio base se consulta.
	 * @param quality Calidad aplicada al ajuste de precio.
	 * @return Precio unitario > 0, o std::nullopt si no hay precio base,
	 * el precio base no es positivo, o el ajuste da <= 0.
	 */
	std::optional<std::int32_t>
	compute_sell_unit_price(const domain::item::Item &item,
			   Quality quality) const;

	/**
	 * @brief Acredita el oro de la venta al jugador y construye el TradeResult OK.
	 *
	 * @param player Jugador que recibe el oro.
	 * @param unit_price Precio unitario efectivo (> 0).
	 * @param quantity Unidades vendidas.
	 * @return TradeResult con status OK, `quantity` y `total` acreditado.
	 */
	TradeResult finalize_sale(domain::player::Player &player,
				  std::int32_t unit_price,
				  std::uint16_t quantity);
};
} // namespace application::market

#endif // STARDEW_VALLEY_MARKET_SERVICE_H
