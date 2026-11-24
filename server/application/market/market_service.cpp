//
// Lógica de compra y venta con los vendedores del mercado.
//

#include "market_service.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>

#include "common/string_utils.h"
#include "server/application/animal/animal_service.h"
#include "server/domain/farming/quality_utils.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "../../domain/world/map/map.h"
#include "../../domain/world/map/map_element.h"
#include "server/domain/world/world.h"
#include "server/domain/player/player.h"

namespace application::market
{

MarketService::MarketService(player::PlayerManager &players,
			     const item::ItemRegistry &items,
			     const domain::config::GameConfig &config,
			     std::vector<domain::market::Vendor> vendors,
			     domain::world::World *world)
	: players_(players)
	, action_energy_cost_(config.player.action_energy_cost)
	, interaction_radius_(config.player.interaction_radius)
	, items_(items)
	, vendors_(std::move(vendors))
	, world_(world)
	, prices_(config.prices)
	, quality_multipliers_(config.quality_multipliers)
	, catalog_size_(config.market.robin_catalog_size)
{
}

void MarketService::set_animal_service(animal::AnimalService *animals) noexcept
{
	animals_ = animals;
}

void MarketService::set_day(const std::uint32_t day) noexcept
{
	day_ = day;
	if (day_ == 0U) {
		day_ = 1U;
	}

	if (active_bonus_ && active_bonus_->day != day_) {
		active_bonus_.reset();
	}

	if (scheduled_bonus_ && scheduled_bonus_->day <= day_) {
		active_bonus_ = scheduled_bonus_;
		active_bonus_->day = day_;
		scheduled_bonus_.reset();
	}
}

std::uint32_t MarketService::get_day() const noexcept
{
	return day_;
}

void MarketService::apply_next_day_bonus(const double discount,
					 const double sell_bonus)
{
	if (discount < 0.0 || discount >= 1.0 || sell_bonus <= 0.0) {
		return;
	}

	scheduled_bonus_ = DayBonus{
		.day = day_ + 1U,
		.discount = discount,
		.sell_bonus = sell_bonus,
	};
}

double MarketService::current_buy_discount() const noexcept
{
	if (!active_bonus_ || active_bonus_->day != day_) {
		return 0.0;
	}
	return active_bonus_->discount;
}

double MarketService::current_sell_bonus() const noexcept
{
	if (!active_bonus_ || active_bonus_->day != day_) {
		return 1.0;
	}
	return active_bonus_->sell_bonus;
}

std::int32_t
MarketService::effective_buy_price(const std::int32_t base_price) const noexcept
{
	const double multiplier = 1.0 - current_buy_discount();
	return std::max<std::int32_t>(
		0, static_cast<std::int32_t>(std::lround(
			   static_cast<double>(base_price) * multiplier)));
}

std::int32_t MarketService::effective_sell_price(
	const std::int32_t base_price) const noexcept
{
	return std::max<std::int32_t>(0,
				      static_cast<std::int32_t>(std::lround(
					      static_cast<double>(base_price) *
					      current_sell_bonus())));
}

const std::vector<domain::market::Vendor> &
MarketService::vendors() const noexcept
{
	return vendors_;
}

const domain::market::Vendor *
MarketService::find_vendor(const std::string_view vendor_id) const noexcept
{
	const auto found = std::ranges::find_if(
		vendors_, [vendor_id](const domain::market::Vendor &vendor) {
			return vendor.id == vendor_id;
		});
	if (found == vendors_.end()) {
		return nullptr;
	}
	return &(*found);
}

std::vector<StockEntry>
MarketService::stock(const std::string_view vendor_id) const
{
	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return {};
	}

	const std::vector<core::ItemId> item_ids =
		vendor->stock_for(day_, catalog_size_);

	std::vector<StockEntry> entries;
	entries.reserve(item_ids.size());

	for (const core::ItemId &item_id : item_ids) {
		std::int32_t buy_price = 0;

		if (const domain::item::Item *item = items_.find(item_id)) {
			if (const auto price = price_for(*item)) {
				buy_price = effective_buy_price(price->buy);
			}
		}

		entries.push_back(StockEntry{ .item_id = item_id,
					      .buy_price = buy_price });
	}
	return entries;
}

std::optional<domain::world::MapPosition>
MarketService::vendor_position(const std::string_view vendor_id) const
{
	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return std::nullopt;
	}

	const std::optional<VendorLocation> location = locate_vendor(*vendor);
	if (!location) {
		return std::nullopt;
	}

	return domain::world::MapPosition{
		.map_id = location->map_id,
		.coordinate = location->position,
	};
}

TradeResult MarketService::buy(const core::PlayerId player_id,
			       const std::string_view vendor_id,
			       const core::ItemId &item_id,
			       const std::uint16_t quantity)
{
	if (quantity == 0) {
		return { .status = TradeStatus::INVALID_QUANTITY };
	}

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { .status = TradeStatus::ERROR };
	}

	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return { .status = TradeStatus::ERROR };
	}

	if (!is_near_vendor(*player, *vendor)) {
		return { .status = TradeStatus::TOO_FAR };
	}

	const domain::item::Item *item = items_.find(item_id);
	if (item == nullptr) {
		return { .status = TradeStatus::UNKNOWN_ITEM };
	}

	if (!vendor_has_in_stock(*vendor, item_id)) {
		return { .status = TradeStatus::NOT_SOLD };
	}

	const std::optional<std::int32_t> unit_price =
		compute_buy_unit_price(*item);
	if (!unit_price) {
		return { .status = TradeStatus::ERROR };
	}

	// El total se calcula en int64 para evitar overflow del producto.
	const std::int64_t total =
		static_cast<std::int64_t>(*unit_price) * quantity;
	if (static_cast<std::int64_t>(player->get_gold()) < total) {
		return { .status = TradeStatus::NOT_ENOUGH_GOLD };
	}

	// Los animales no van al inventario.
	if (is_animal_item(item_id)) {
		return buy_animal(*player, item_id, quantity, total);
	}
	return buy_inventory_item(*player, *item, quantity, total);
}

bool MarketService::vendor_has_in_stock(const domain::market::Vendor &vendor,
					const core::ItemId &item_id) const
{
	// `stock_for` depende del día y del catálogo.
	const std::vector<core::ItemId> stock =
		vendor.stock_for(day_, catalog_size_);
	return std::ranges::find(stock, item_id) != stock.end();
}

std::optional<std::int32_t>
MarketService::compute_buy_unit_price(const domain::item::Item &item) const
{
	const std::optional<domain::config::ProductPrice> price =
		price_for(item);
	if (!price || price->buy <= 0) {
		return std::nullopt;
	}

	const std::int32_t unit_price = effective_buy_price(price->buy);
	if (unit_price <= 0) {
		return std::nullopt;
	}
	return unit_price;
}

TradeResult MarketService::buy_animal(domain::player::Player &player,
				      const core::ItemId &item_id,
				      const std::uint16_t quantity,
				      const std::int64_t total)
{
	const core::AnimalId animal_id{ item_id.value() };
	if (!animals_->defines(animal_id)) {
		return { .status = TradeStatus::ERROR };
	}

	const std::uint16_t capacity = animals_->capacity(animal_id);
	const std::uint16_t current = animals_->count(animal_id);
	if (current >= capacity ||
	    quantity > static_cast<std::uint16_t>(capacity - current)) {
		return { .status = TradeStatus::ANIMAL_LIMIT_REACHED };
	}

	// El animal se deposita directamente en la granja compartida.
	if (animals_->add(animal_id, quantity).granted != quantity) {
		return { .status = TradeStatus::ANIMAL_LIMIT_REACHED };
	}
	return finalize_purchase(player, quantity, total, true);
}

TradeResult MarketService::buy_inventory_item(domain::player::Player &player,
					      const domain::item::Item &item,
					      const std::uint16_t quantity,
					      const std::int64_t total)
{
	const domain::item::ItemStack stack{ .id = item.id,
					     .quantity = quantity,
					     .quality = Quality::BASE };

	if (player.get_inventory().free_space_for(stack, item.max_stack) <
	    quantity) {
		return { .status = TradeStatus::INVENTORY_FULL };
	}

	const std::uint16_t remaining =
		player.get_inventory().add(stack, item.max_stack);
	if (remaining != 0) {
		return { .status = TradeStatus::ERROR };
	}

	return finalize_purchase(player, quantity, total, false);
}

TradeResult MarketService::finalize_purchase(domain::player::Player &player,
					     const std::uint16_t quantity,
					     const std::int64_t total,
					     const bool is_animal)
{
	// Puedo castear porque verifique en `buy`.
	player.set_gold(static_cast<std::int32_t>(player.get_gold() - total));

	return TradeResult{
		.status = TradeStatus::OK,
		.quantity = quantity,
		.total = static_cast<std::int32_t>(total),
		.animal = is_animal,
	};
}

TradeResult MarketService::sell(const core::PlayerId player_id,
				const std::string_view vendor_id,
				const core::ItemId &item_id, Quality quality,
				const std::uint16_t quantity)
{
	if (quantity == 0) {
		return { .status = TradeStatus::INVALID_QUANTITY };
	}

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { .status = TradeStatus::ERROR };
	}

	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return { .status = TradeStatus::ERROR };
	}

	if (!is_near_vendor(*player, *vendor)) {
		return { .status = TradeStatus::TOO_FAR };
	}

	// Los animales no se venden desde el inventario.
	if (is_animal_item(item_id)) {
		return sell_animal(*player, *vendor, item_id, quality,
				   quantity);
	}
	return sell_inventory_item(*player, *vendor, item_id, quality,
				   quantity);
}

bool MarketService::is_animal_item(const core::ItemId &item_id) const
{
	if (animals_ == nullptr) {
		return false;
	}
	const domain::item::Item *item = items_.find(item_id);
	return item != nullptr &&
	       item->category == domain::item::ItemCategory::Animal;
}

TradeResult MarketService::sell_animal(domain::player::Player &player,
				       const domain::market::Vendor &vendor,
				       const core::ItemId &item_id,
				       const Quality quality,
				       const std::uint16_t quantity)
{
	const domain::item::Item *item = items_.find(item_id);
	if (!vendor.buys_item(item_id)) {
		return { .status = TradeStatus::NOT_BOUGHT };
	}

	const core::AnimalId animal_id{ item_id.value() };
	if (!animals_->defines(animal_id)) {
		return { .status = TradeStatus::ERROR };
	}

	const std::uint16_t current = animals_->count(animal_id);
	if (current < quantity) {
		return { .status = TradeStatus::ANIMAL_NOT_FOUND };
	}

	const std::optional<std::int32_t> unit_price =
		compute_sell_unit_price(*item, quality);
	if (!unit_price) {
		return { .status = TradeStatus::ERROR };
	}

	// Se descuenta el stock antes que el oro para no pagar si el remove falla.
	if (animals_->remove(animal_id, quantity) != quantity) {
		return { .status = TradeStatus::ANIMAL_NOT_FOUND };
	}
	TradeResult result = finalize_sale(player, *unit_price, quantity);
	result.animal = true;
	return result;
}

TradeResult MarketService::sell_inventory_item(
	domain::player::Player &player, const domain::market::Vendor &vendor,
	const core::ItemId &item_id, const Quality quality,
	const std::uint16_t quantity)
{
	domain::inventory::Inventory &inventory = player.get_inventory();
	const std::optional<std::size_t> slot =
		inventory.find_slot(item_id, quality);
	if (!slot.has_value()) {
		return { .status = TradeStatus::NOT_IN_INVENTORY };
	}

	const std::size_t slot_index = slot.value();
	const domain::inventory::InventorySlot &inventory_slot =
		inventory.at(slot_index);
	if (inventory_slot.empty() || inventory_slot.quantity < quantity) {
		return { .status = TradeStatus::NOT_ENOUGH_ITEMS };
	}

	const domain::item::Item *item = items_.find(inventory_slot.id);
	if (item == nullptr) {
		return { .status = TradeStatus::ERROR };
	}

	if (!item->is_sellable()) {
		return { .status = TradeStatus::NOT_SELLABLE };
	}

	if (!vendor.buys_item(inventory_slot.id)) {
		return { .status = TradeStatus::NOT_BOUGHT };
	}

	const std::optional<std::int32_t> unit_price =
		compute_sell_unit_price(*item, inventory_slot.quality);
	if (!unit_price) {
		return { .status = TradeStatus::ERROR };
	}

	const std::uint16_t removed = inventory.remove(slot_index, quantity);
	if (removed != quantity) {
		return { .status = TradeStatus::ERROR };
	}

	return finalize_sale(player, *unit_price, quantity);
}

std::optional<std::int32_t>
MarketService::compute_sell_unit_price(const domain::item::Item &item,
				       const Quality quality) const
{
	// Sin precio base no hay venta posible.
	const std::optional<domain::config::ProductPrice> price =
		price_for(item);
	if (!price || price->sell <= 0) {
		return std::nullopt;
	}

	const std::int32_t quality_price =
		domain::farming::QualityUtils::adjusted_price(
			price->sell, quality, quality_multipliers_);
	const std::int32_t unit_price = effective_sell_price(quality_price);
	if (unit_price <= 0) {
		return std::nullopt;
	}
	return unit_price;
}

TradeResult MarketService::finalize_sale(domain::player::Player &player,
					 const std::int32_t unit_price,
					 const std::uint16_t quantity)
{
	// El oro se acumula en int64 para evitar overflow del producto, y se
	// recorta a INT32_MAX antes de asignarlo al jugador.
	constexpr std::int64_t MAX_GOLD =
		std::numeric_limits<std::int32_t>::max();
	const std::int64_t total =
		static_cast<std::int64_t>(unit_price) * quantity;
	const std::int64_t new_gold = std::min(
		static_cast<std::int64_t>(player.get_gold()) + total, MAX_GOLD);
	player.set_gold(static_cast<std::int32_t>(new_gold));

	return TradeResult{
		.status = TradeStatus::OK,
		.quantity = quantity,
		.total = static_cast<std::int32_t>(std::min(total, MAX_GOLD)),
	};
}

bool MarketService::start_talking(const core::PlayerId player_id,
				  const std::string_view &vendor_id)
{
	domain::player::Player *player = players_.find(player_id);
	if (player != nullptr && !player->perform_action(action_energy_cost_)) {
		return false;
	}
	trade_connections_[player_id] = vendor_id;
	return true;
}

std::optional<std::string>
MarketService::talking_to(const core::PlayerId player_id) const
{
	const auto it = trade_connections_.find(player_id);
	if (it != trade_connections_.end()) {
		return it->second;
	}
	return std::nullopt;
}

const domain::config::GameConfig::PriceTable *
MarketService::price_table_for(const domain::item::Item &item) const noexcept
{
	switch (item.category) {
	case domain::item::ItemCategory::Material:
		return &prices_.materials;
	case domain::item::ItemCategory::Crop:
		return &prices_.crops;
	case domain::item::ItemCategory::AnimalProduct:
		return &prices_.animal_products;
	case domain::item::ItemCategory::Animal:
		return &prices_.animals;
	case domain::item::ItemCategory::Seed:
		return &prices_.seeds;
	case domain::item::ItemCategory::Decoration:
		return &prices_.decorations;
	case domain::item::ItemCategory::Tool:
	case domain::item::ItemCategory::Weapon:
	case domain::item::ItemCategory::Misc:
		return nullptr;
	}
	return nullptr;
}

std::optional<domain::config::ProductPrice>
MarketService::price_for(const domain::item::Item &item) const
{
	const domain::config::GameConfig::PriceTable *table =
		price_table_for(item);
	if (table == nullptr) {
		return std::nullopt;
	}

	const auto found = table->find(item.id.value());
	if (found == table->end()) {
		return std::nullopt;
	}
	return found->second;
}

std::optional<MarketService::VendorLocation>
MarketService::locate_vendor(const domain::market::Vendor &vendor) const
{
	if (world_ == nullptr) {
		return std::nullopt;
	}

	for (const domain::world::Map *map : world_->all_maps()) {
		for (const domain::world::MapElement &element :
		     map->get_elements()) {
			if (!element_matches_vendor(element, vendor)) {
				continue;
			}
			return VendorLocation{
				.map_id = map->get_id(),
				.position = element.position,
			};
		}
	}
	return std::nullopt;
}

bool MarketService::is_near_vendor(const domain::player::Player &player,
				   const domain::market::Vendor &vendor) const
{
	const std::optional<VendorLocation> location = locate_vendor(vendor);
	if (!location) {
		return false;
	}

	const domain::world::MapPosition position = player.get_position();
	return position.map_id == location->map_id &&
	       position.coordinate.distance_to(location->position) <=
		       interaction_radius_;
}

bool MarketService::can_trade(const core::PlayerId player_id,
			      const std::string_view vendor_id) const
{
	const domain::player::Player *player = players_.find(player_id);
	if (!player) {
		return false;
	}
	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (!vendor) {
		return false;
	}
	return is_near_vendor(*player, *vendor);
}

bool MarketService::element_matches_vendor(
	const domain::world::MapElement &element,
	const domain::market::Vendor &vendor) const
{
	if (element.type != domain::world::MapElementType::Npc) {
		return false;
	}

	const std::string vendor_id = StringUtils::to_lower(vendor.id);
	const std::string vendor_name = StringUtils::to_lower(vendor.name);
	const auto matches = [&vendor_id,
			      &vendor_name](const std::string_view &value) {
		const std::string candidate =
			StringUtils::to_lower(std::string{ value });
		return !candidate.empty() &&
		       (candidate == vendor_id || candidate == vendor_name);
	};

	if (element.npc_id && matches(*element.npc_id)) {
		return true;
	}

	return false;
}
} // namespace application::market
