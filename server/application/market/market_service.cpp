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
			     const domain::config::GameConfig *config,
			     std::vector<domain::market::Vendor> vendors,
			     domain::world::World *world)
	: players_(players)
	, items_(items)
	, vendors_(std::move(vendors))
	, world_(world)
{
	if (config == nullptr) {
		return;
	}

	prices_ = config->prices;
	quality_multipliers_ = config->quality_multipliers;
	catalog_size_ = config->market.robin_catalog_size;
	action_energy_cost_ = config->player.action_energy_cost;
	interaction_radius_ = config->player.interaction_radius;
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
	const auto found =
		std::find_if(vendors_.begin(), vendors_.end(),
			     [vendor_id](const domain::market::Vendor &vendor) {
				     return vendor.id == vendor_id;
			     });
	return found == vendors_.end() ? nullptr : &*found;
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

		entries.push_back(StockEntry{ item_id, buy_price });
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
		return { TradeStatus::INVALID_QUANTITY };
	}

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { TradeStatus::ERROR };
	}

	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return { TradeStatus::ERROR };
	}

	if (!is_near_vendor(*player, *vendor)) {
		return { TradeStatus::TOO_FAR };
	}

	const domain::item::Item *item = items_.find(item_id);
	if (item == nullptr) {
		return { TradeStatus::UNKNOWN_ITEM };
	}

	const std::vector<core::ItemId> stock =
		vendor->stock_for(day_, catalog_size_);
	if (std::find(stock.begin(), stock.end(), item_id) == stock.end()) {
		return { TradeStatus::NOT_SOLD };
	}

	const std::optional<domain::config::ProductPrice> price =
		price_for(*item);
	if (!price || price->buy <= 0) {
		return { TradeStatus::ERROR };
	}

	const std::int32_t unit_price = effective_buy_price(price->buy);
	if (unit_price <= 0) {
		return { TradeStatus::ERROR };
	}

	const std::int64_t gold = player->get_gold();
	const std::int64_t total =
		static_cast<std::int64_t>(unit_price) * quantity;
	if (gold < total) {
		return { TradeStatus::NOT_ENOUGH_GOLD };
	}

	if (animals_ != nullptr &&
	    item->category == domain::item::ItemCategory::Animal) {
		const core::AnimalId animal_id{ item_id.value() };
		if (!animals_->defines(animal_id)) {
			return { TradeStatus::ERROR };
		}

		const std::uint16_t capacity = animals_->capacity(animal_id);
		const std::uint16_t current =
			animals_->count(player_id, animal_id);
		if (current >= capacity ||
		    quantity > static_cast<std::uint16_t>(capacity - current)) {
			return { TradeStatus::ANIMAL_LIMIT_REACHED };
		}

		const animal::AnimalGrantResult granted =
			animals_->add(player_id, animal_id, quantity);
		if (granted.granted != quantity) {
			(void)animals_->remove(player_id, animal_id,
					       granted.granted);
			return { TradeStatus::ERROR };
		}

		player->set_gold(static_cast<std::int32_t>(gold - total));
		return TradeResult{ TradeStatus::OK, quantity,
				    static_cast<std::int32_t>(total), true };
	}

	const domain::item::ItemStack stack{ item_id, quantity, Quality::BASE };
	if (player->get_inventory().free_space_for(stack, item->max_stack) <
	    quantity) {
		return { TradeStatus::INVENTORY_FULL };
	}

	const std::uint16_t remaining =
		player->get_inventory().add(stack, item->max_stack);
	if (remaining != 0) {
		return { TradeStatus::ERROR };
	}

	player->set_gold(static_cast<std::int32_t>(gold - total));
	return TradeResult{ TradeStatus::OK, quantity,
			    static_cast<std::int32_t>(total) };
}

TradeResult MarketService::sell(const core::PlayerId player_id,
				const std::string_view vendor_id,
				const core::ItemId &item_id, Quality quality,
				const std::uint16_t quantity)
{
	if (quantity == 0) {
		return { TradeStatus::INVALID_QUANTITY };
	}

	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { TradeStatus::ERROR };
	}

	const domain::market::Vendor *vendor = find_vendor(vendor_id);
	if (vendor == nullptr) {
		return { TradeStatus::ERROR };
	}

	if (!is_near_vendor(*player, *vendor)) {
		return { TradeStatus::TOO_FAR };
	}

	const domain::item::Item *animal_item = items_.find(item_id);
	if (animals_ != nullptr && animal_item != nullptr &&
	    animal_item->category == domain::item::ItemCategory::Animal) {
		const core::AnimalId animal_id{ item_id.value() };
		if (!animals_->defines(animal_id)) {
			return { TradeStatus::ERROR };
		}
		const std::uint16_t current =
			animals_->count(player_id, animal_id);
		if (current < quantity) {
			return { TradeStatus::ANIMAL_NOT_FOUND };
		}

		const std::optional<domain::config::ProductPrice> price =
			price_for(*animal_item);
		if (!price || price->sell <= 0) {
			return { TradeStatus::ERROR };
		}
		const std::int32_t unit_price = effective_sell_price(
			domain::farming::QualityUtils::adjusted_price(
				price->sell, quality, quality_multipliers_));
		if (unit_price <= 0) {
			return { TradeStatus::ERROR };
		}

		(void)animals_->remove(player_id, animal_id, quantity);
		const std::int64_t total =
			static_cast<std::int64_t>(unit_price) * quantity;
		constexpr std::int64_t MAX_GOLD =
			std::numeric_limits<std::int32_t>::max();
		const std::int64_t new_gold = std::min(
			static_cast<std::int64_t>(player->get_gold()) + total,
			MAX_GOLD);
		player->set_gold(static_cast<std::int32_t>(new_gold));
		return TradeResult{ TradeStatus::OK, quantity,
				    static_cast<std::int32_t>(total) };
	}

	domain::inventory::Inventory &inventory = player->get_inventory();
	const std::optional<std::size_t> slot =
		inventory.find_slot(item_id, quality);
	if (!slot.has_value()) {
		return { TradeStatus::NOT_IN_INVENTORY };
	}

	const domain::inventory::InventorySlot &inventory_slot =
		inventory.at(slot.value());
	if (inventory_slot.empty() || inventory_slot.quantity < quantity) {
		return { TradeStatus::NOT_ENOUGH_ITEMS };
	}

	const domain::item::Item *item = items_.find(inventory_slot.id);
	if (item == nullptr) {
		return { TradeStatus::ERROR };
	}

	if (!item->is_sellable()) {
		return { TradeStatus::NOT_SELLABLE };
	}

	if (!vendor->buys_item(inventory_slot.id)) {
		return { TradeStatus::NOT_BOUGHT };
	}

	const std::optional<domain::config::ProductPrice> price =
		price_for(*item);
	if (!price || price->sell <= 0) {
		return { TradeStatus::ERROR };
	}

	const std::int32_t quality_price =
		domain::farming::QualityUtils::adjusted_price(
			price->sell, inventory_slot.quality,
			quality_multipliers_);
	const std::int32_t unit_price = effective_sell_price(quality_price);
	if (unit_price <= 0) {
		return { TradeStatus::ERROR };
	}

	const std::uint16_t removed = inventory.remove(slot.value(), quantity);
	if (removed != quantity) {
		return { TradeStatus::ERROR };
	}

	const std::int64_t total =
		static_cast<std::int64_t>(unit_price) * quantity;
	constexpr std::int64_t MAX_GOLD =
		std::numeric_limits<std::int32_t>::max();
	const std::int64_t new_gold =
		std::min(static_cast<std::int64_t>(player->get_gold()) + total,
			 MAX_GOLD);
	player->set_gold(static_cast<std::int32_t>(new_gold));

	return TradeResult{
		TradeStatus::OK,
		quantity,
		static_cast<std::int32_t>(std::min(total, MAX_GOLD)),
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
	} else {
		return std::nullopt;
	}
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
		// El editor todavía no exportó la posición del NPC: se permite
		// comerciar para no bloquear el mercado mientras tanto.
		return true;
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
