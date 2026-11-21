//
// Casos de uso del centro comunitario.
//

#include "community_center_service.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>

#include "server/domain/inventory/inventory_slot.h"
#include "server/application/animal/animal_service.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "common/quality.h"

namespace application::community
{
namespace
{
/**
 * @brief Traduce el identificador de contenido de un animal al ítem que lo
 * representa en el inventario.
 *
 * Los animales se guardan como ítems, pero la recompensa usa `AnimalId` para
 * no mezclar ambos conceptos en el dominio.
 */
[[nodiscard]] core::ItemId
animal_item_id(const core::AnimalId &animal_id) noexcept
{
	return core::ItemId{ animal_id.value() };
}

[[nodiscard]] std::string_view
condition_name(const domain::community::KillCondition condition) noexcept
{
	switch (condition) {
	case domain::community::KillCondition::None:
		return "";
	case domain::community::KillCondition::ConsecutiveRooms:
		return "in consecutive rooms";
	case domain::community::KillCondition::SamePair:
		return "from the same pair";
	case domain::community::KillCondition::SameGroup:
		return "from the same group";
	case domain::community::KillCondition::NoDamageInRoom:
		return "without taking damage";
	}
	return "";
}
} // namespace

CommunityCenterService::CommunityCenterService(
	player::PlayerManager &players, const item::ItemRegistry &items,
	std::vector<domain::community::CommunitySet> sets,
	const domain::config::GameConfig *config)
	: players_(players)
	, items_(items)
	, center_(std::move(sets))
{
	if (config != nullptr) {
		animal_caps_ = config->animals;
		animal_prices_ = config->prices.animals;
	}
}

CommunityActionResult CommunityCenterService::deposit_item(
	const core::PlayerId player_id, const std::string_view &set_id,
	const std::size_t requirement_index, const std::uint16_t quantity,
	Quality quality)
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { CommunityActionStatus::UnknownPlayer };
	}
	if (quantity == 0) {
		return { CommunityActionStatus::InvalidAmount };
	}

	const std::optional<std::size_t> set_index = center_.index_of(set_id);
	if (!set_index) {
		return { CommunityActionStatus::UnknownSet };
	}
	if (center_.set_claimed(*set_index)) {
		return { CommunityActionStatus::AlreadyClaimed };
	}

	const std::optional<domain::community::SetStatus> status =
		center_.status_of(*set_index);
	if (!status || requirement_index >= status->requirements.size()) {
		return { CommunityActionStatus::UnknownRequirement };
	}

	const domain::community::RequirementStatus &requirement_status =
		status->requirements[requirement_index];
	const domain::community::Requirement &requirement =
		*requirement_status.definition;
	if (requirement.kind != domain::community::RequirementKind::Item) {
		return { CommunityActionStatus::WrongRequirementKind };
	}
	if (requirement_status.complete) {
		return { CommunityActionStatus::RequirementComplete };
	}
	if (quality < requirement.min_quality) {
		return { CommunityActionStatus::QualityTooLow };
	}

	const std::int32_t missing =
		requirement_status.target - requirement_status.current;
	const std::uint16_t available =
		count_items(*player, requirement, quality);
	if (available == 0) {
		return { CommunityActionStatus::NotEnoughItems };
	}

	const std::uint16_t requested = static_cast<std::uint16_t>(
		std::min<std::int32_t>(quantity, missing));
	const std::uint16_t to_deposit = std::min(available, requested);
	const std::uint16_t removed =
		remove_items(*player, requirement, to_deposit, quality);
	if (removed == 0) {
		return { CommunityActionStatus::NotEnoughItems };
	}

	const std::int32_t accepted =
		center_.add_progress(*set_index, requirement_index, removed);

	CommunityActionResult result;
	result.status = CommunityActionStatus::Ok;
	result.amount = accepted;
	result.set_completed = center_.set_complete(*set_index);
	return result;
}

CommunityActionResult CommunityCenterService::deposit_gold(
	const core::PlayerId player_id, const std::string_view &set_id,
	const std::size_t requirement_index, const std::int32_t amount)
{
	domain::player::Player *player = players_.find(player_id);
	if (player == nullptr) {
		return { CommunityActionStatus::UnknownPlayer };
	}
	if (amount <= 0) {
		return { CommunityActionStatus::InvalidAmount };
	}

	const std::optional<std::size_t> set_index = center_.index_of(set_id);
	if (!set_index) {
		return { CommunityActionStatus::UnknownSet };
	}
	if (center_.set_claimed(*set_index)) {
		return { CommunityActionStatus::AlreadyClaimed };
	}

	const std::optional<domain::community::SetStatus> status =
		center_.status_of(*set_index);
	if (!status || requirement_index >= status->requirements.size()) {
		return { CommunityActionStatus::UnknownRequirement };
	}

	const domain::community::RequirementStatus &requirement_status =
		status->requirements[requirement_index];
	const domain::community::Requirement &requirement =
		*requirement_status.definition;
	if (requirement.kind !=
	    domain::community::RequirementKind::DonateGold) {
		return { CommunityActionStatus::WrongRequirementKind };
	}
	if (requirement_status.complete) {
		return { CommunityActionStatus::RequirementComplete };
	}

	const std::int32_t missing =
		requirement_status.target - requirement_status.current;
	const std::int32_t gold = player->get_gold();
	if (gold <= 0) {
		return { CommunityActionStatus::NotEnoughGold };
	}

	const std::int32_t to_deposit = std::min({ amount, missing, gold });
	if (to_deposit <= 0) {
		return { CommunityActionStatus::NotEnoughGold };
	}

	player->set_gold(gold - to_deposit);
	const std::int32_t accepted =
		center_.add_progress(*set_index, requirement_index, to_deposit);

	CommunityActionResult result;
	result.status = CommunityActionStatus::Ok;
	result.amount = accepted;
	result.set_completed = center_.set_complete(*set_index);
	return result;
}

CommunityActionResult
CommunityCenterService::donate_gold(core::PlayerId player_id,
				    std::int32_t amount)
{
	std::optional<RequirementLocation> requirement = find_requirement(
		domain::community::RequirementKind::DonateGold);
	if (requirement.has_value()) {
		RequirementLocation location = requirement.value();
		return deposit_gold(player_id, location.set_id, location.index,
				    amount);
	} else {
		return CommunityActionResult{
			CommunityActionStatus::UnknownRequirement
		};
	}
}

CommunityActionResult
CommunityCenterService::donate_item(core::PlayerId player_id,
				    const core::ItemId &item_id,
				    std::uint16_t quantity, Quality quality)
{
	std::optional<RequirementLocation> requirement = find_requirement(
		domain::community::RequirementKind::Item, item_id);
	if (requirement.has_value()) {
		RequirementLocation location = requirement.value();
		return deposit_item(player_id, location.set_id, location.index,
				    quantity, quality);
	} else {
		return CommunityActionResult{
			CommunityActionStatus::UnknownRequirement
		};
	}
}

CommunityActionResult
CommunityCenterService::verify(const core::PlayerId player_id,
			       const std::string_view &set_id)
{
	if (players_.find(player_id) == nullptr) {
		return { CommunityActionStatus::UnknownPlayer };
	}

	const std::optional<std::size_t> set_index = center_.index_of(set_id);
	if (!set_index) {
		return { CommunityActionStatus::UnknownSet };
	}
	if (center_.set_claimed(*set_index)) {
		return { CommunityActionStatus::AlreadyClaimed };
	}
	if (!center_.set_complete(*set_index)) {
		return { CommunityActionStatus::SetNotComplete };
	}

	const domain::community::CommunitySet &set = center_.sets()[*set_index];
	if (!center_.claim(*set_index)) {
		return { CommunityActionStatus::AlreadyClaimed };
	}

	apply_reward(set.reward);

	CommunityActionResult result;
	result.status = CommunityActionStatus::Ok;
	result.set_completed = true;
	result.game_completed = center_.all_claimed();
	if (result.game_completed) {
		notify_completion();
	}
	return result;
}

void CommunityCenterService::on_enemy_killed(
	const domain::community::EnemyDefeat &event)
{
	center_.record_enemy_defeat(event);
}

void CommunityCenterService::record_player_damage(
	const core::PlayerId player_id) noexcept
{
	center_.record_player_damage(player_id);
}

void CommunityCenterService::observe_player_room(const core::PlayerId player_id,
						 const core::MapId map_id,
						 const bool has_skull,
						 const bool alive)
{
	center_.observe_player_room(player_id, map_id, has_skull, alive);
}

std::vector<domain::community::SetStatus>
CommunityCenterService::statuses() const
{
	return center_.statuses();
}

// TODO: Borrar cuando el cliente tenga la vista implementada
std::string CommunityCenterService::status_text() const
{
	std::ostringstream text;
	text << "Community Center";

	for (const domain::community::SetStatus &status : center_.statuses()) {
		if (status.definition == nullptr) {
			continue;
		}

		std::size_t completed = 0;
		for (const domain::community::RequirementStatus &requirement :
		     status.requirements) {
			if (requirement.complete) {
				// cppcheck-suppress useStlAlgorithm
				++completed;
			}
		}

		text << "\n"
		     << status.definition->name << " (" << completed << "/"
		     << status.requirements.size() << ")";
		if (status.claimed) {
			text << " [claimed]";
		} else if (status.complete) {
			text << " [completed]";
		}

		for (const domain::community::RequirementStatus &requirement :
		     status.requirements) {
			if (requirement.definition == nullptr) {
				continue;
			}

			const domain::community::Requirement &definition =
				*requirement.definition;
			text << "\n  - ";

			switch (definition.kind) {
			case domain::community::RequirementKind::Item:
				text << definition.item_id.value() << " ("
				     << QualityUtils::quality_name(
						definition.min_quality)
				     << ")";
				break;
			case domain::community::RequirementKind::DonateGold:
				text << "gold";
				break;
			case domain::community::RequirementKind::KillEnemy:
				text << definition.enemy_id;
				break;
			case domain::community::RequirementKind::SurviveEnemy:
				text << "survive " << definition.enemy_id;
				break;
			}

			if (definition.kind ==
				    domain::community::RequirementKind::KillEnemy ||
			    definition.kind ==
				    domain::community::RequirementKind::
					    SurviveEnemy) {
				const std::string_view condition =
					condition_name(definition.condition);
				if (!condition.empty()) {
					text << " " << condition;
				}
			}

			text << ": " << requirement.current << "/"
			     << requirement.target;
			if (requirement.complete) {
				text << " [ok]";
			}
		}
	}

	return text.str();
}

bool CommunityCenterService::all_complete() const noexcept
{
	return center_.all_complete();
}

bool CommunityCenterService::all_claimed() const noexcept
{
	return center_.all_claimed();
}

void CommunityCenterService::force_complete(const std::string_view &set_id)
{
	const std::optional<std::size_t> index = center_.index_of(set_id);
	if (!index) {
		return;
	}
	center_.force_complete(*index);
}

void CommunityCenterService::force_complete_all()
{
	for (std::size_t i = 0; i < center_.size(); ++i) {
		center_.force_complete(i);
	}
}

const domain::community::CommunityCenter &
CommunityCenterService::center() const noexcept
{
	return center_;
}

void CommunityCenterService::set_market_bonus_receiver(
	IMarketBonusReceiver *receiver) noexcept
{
	market_bonus_ = receiver;
}

void CommunityCenterService::set_animal_service(
	animal::AnimalService *animals) noexcept
{
	animals_ = animals;
}

void CommunityCenterService::set_completion_handler(
	std::function<void()> handler)
{
	completion_handler_ = std::move(handler);
}

std::uint16_t CommunityCenterService::count_items(
	const domain::player::Player &player,
	const domain::community::Requirement &requirement,
	Quality quality) const
{
	const domain::inventory::Inventory &inventory = player.get_inventory();
	std::uint32_t total = 0;

	for (std::size_t slot = 0; slot < inventory.capacity(); ++slot) {
		const domain::inventory::InventorySlot &entry =
			inventory.at(slot);
		if (entry.empty() || entry.id != requirement.item_id ||
		    quality != entry.quality) {
			continue;
		}
		total += entry.quantity;
	}

	return static_cast<std::uint16_t>(std::min<std::uint32_t>(
		total, std::numeric_limits<std::uint16_t>::max()));
}

std::uint16_t CommunityCenterService::remove_items(
	domain::player::Player &player,
	const domain::community::Requirement &requirement,
	const std::uint16_t quantity, Quality quality) const
{
	if (quantity == 0) {
		return 0;
	}

	domain::inventory::Inventory &inventory = player.get_inventory();
	std::uint16_t remaining = quantity;

	for (std::size_t slot = 0; slot < inventory.capacity() && remaining > 0;
	     ++slot) {
		const domain::inventory::InventorySlot &entry =
			inventory.at(slot);
		if (entry.empty() || entry.id != requirement.item_id ||
		    quality != entry.quality) {
			continue;
		}

		const std::uint16_t removed = inventory.remove(
			slot, std::min(entry.quantity, remaining));
		remaining = static_cast<std::uint16_t>(remaining - removed);
	}

	return static_cast<std::uint16_t>(quantity - remaining);
}

void CommunityCenterService::apply_reward(
	const domain::community::Reward &reward)
{
	switch (reward.kind) {
	case domain::community::RewardKind::Seeds:
		for (domain::player::Player *player : players_.all()) {
			if (player != nullptr) {
				grant_seeds(*player, reward);
			}
		}
		break;
	case domain::community::RewardKind::Gold:
		for (domain::player::Player *player : players_.all()) {
			if (player != nullptr) {
				grant_gold(*player, reward.amount);
			}
		}
		break;
	case domain::community::RewardKind::Animals:
		for (domain::player::Player *player : players_.all()) {
			if (player != nullptr) {
				grant_animals(*player, reward);
			}
		}
		break;
	case domain::community::RewardKind::Stats:
		for (domain::player::Player *player : players_.all()) {
			if (player != nullptr) {
				grant_stats(*player, reward);
			}
		}
		break;
	case domain::community::RewardKind::MarketBonus:
		if (market_bonus_ != nullptr) {
			market_bonus_->apply_next_day_bonus(
				reward.next_day_discount,
				reward.next_day_sell_bonus);
		}
		break;
	}
}

void CommunityCenterService::grant_seeds(
	domain::player::Player &player,
	const domain::community::Reward &reward) const
{
	for (const core::ItemId &seed_id : reward.seeds) {
		const domain::item::Item *seed = items_.find(seed_id);
		if (seed == nullptr || reward.seeds_each <= 0) {
			continue;
		}

		(void)player.get_inventory().add(
			domain::item::ItemStack{
				seed_id,
				static_cast<std::uint16_t>(reward.seeds_each),
				Quality::BASE },
			seed->max_stack);
	}
}

void CommunityCenterService::grant_gold(domain::player::Player &player,
					const std::int32_t amount) noexcept
{
	if (amount <= 0) {
		return;
	}

	constexpr std::int64_t MAX_GOLD =
		std::numeric_limits<std::int32_t>::max();
	const std::int64_t total =
		static_cast<std::int64_t>(player.get_gold()) + amount;
	player.set_gold(static_cast<std::int32_t>(std::min(total, MAX_GOLD)));
}

void CommunityCenterService::grant_animals(
	domain::player::Player &player,
	const domain::community::Reward &reward) const
{
	if (animals_ != nullptr) {
		for (const domain::community::AnimalReward &entry :
		     reward.animals) {
			if (entry.quantity <= 0) {
				continue;
			}

			const std::uint16_t requested = static_cast<
				std::uint16_t>(std::min<std::int32_t>(
				entry.quantity,
				std::numeric_limits<std::uint16_t>::max()));
			const animal::AnimalGrantResult granted = animals_->add(
				player.get_id(), entry.animal_id, requested);
			if (reward.fallback_to_gold_if_at_cap &&
			    granted.rejected > 0) {
				grant_gold(player,
					   granted.rejected *
						   animal_fallback_gold(
							   entry.animal_id));
			}
		}
		return;
	}

	for (const domain::community::AnimalReward &entry : reward.animals) {
		const core::ItemId item_id = animal_item_id(entry.animal_id);
		const domain::item::Item *animal = items_.find(item_id);
		if (animal == nullptr || entry.quantity <= 0) {
			continue;
		}

		std::int32_t cap = 0;
		const auto configured =
			animal_caps_.find(entry.animal_id.value());
		if (configured != animal_caps_.end()) {
			cap = static_cast<std::int32_t>(
				configured->second.max_per_farm);
		}

		const std::int32_t current =
			player.get_inventory().count(item_id);
		const std::int32_t allowed =
			cap > 0 ? std::max(0, cap - current) : entry.quantity;
		const std::int32_t to_add = std::min(entry.quantity, allowed);

		const std::uint16_t remaining = player.get_inventory().add(
			domain::item::ItemStack{
				item_id, static_cast<std::uint16_t>(to_add),
				Quality::BASE },
			animal->max_stack);
		const std::int32_t granted = to_add - remaining;
		const std::int32_t missed = entry.quantity - granted;

		if (reward.fallback_to_gold_if_at_cap && missed > 0) {
			grant_gold(player, missed * animal_fallback_gold(
							    entry.animal_id));
		}
	}
}

void CommunityCenterService::grant_stats(
	domain::player::Player &player,
	const domain::community::Reward &reward) noexcept
{
	const int old_max_health = player.get_max_health();
	const int old_max_energy = player.get_max_energy();

	const int new_max_health =
		std::max(1, static_cast<int>(std::lround(
				    static_cast<double>(old_max_health) *
				    (1.0 + reward.health_pct))));
	const int new_max_energy =
		std::max(1, static_cast<int>(std::lround(
				    static_cast<double>(old_max_energy) *
				    (1.0 + reward.energy_pct))));

	const int health_bonus = std::max(0, new_max_health - old_max_health);
	const int energy_bonus = std::max(0, new_max_energy - old_max_energy);

	domain::player::Vitals vitals{
		.health = std::min(new_max_health,
				   player.get_health() + health_bonus),
		.max_health = new_max_health,
		.energy = std::min(new_max_energy,
				   player.get_energy() + energy_bonus),
		.max_energy = new_max_energy,
	};
	player.set_vitals(vitals);
}

std::int32_t CommunityCenterService::animal_fallback_gold(
	const core::AnimalId &animal_id) const noexcept
{
	const auto price = animal_prices_.find(animal_id.value());
	if (price == animal_prices_.end()) {
		return 0;
	}

	if (price->second.buy > 0) {
		return price->second.buy;
	}
	return std::max(0, price->second.sell);
}

void CommunityCenterService::notify_completion() const
{
	if (completion_handler_) {
		completion_handler_();
	}
}

std::optional<CommunityCenterService::RequirementLocation>
CommunityCenterService::find_requirement(
	const domain::community::RequirementKind kind,
	const core::ItemId &item_id) const
{
	for (const domain::community::CommunitySet &set : center_.sets()) {
		for (std::size_t i = 0; i < set.requirements.size(); ++i) {
			const domain::community::Requirement &requirement =
				set.requirements[i];
			if (requirement.kind != kind) {
				continue;
			}
			if (kind == domain::community::RequirementKind::Item &&
			    requirement.item_id != item_id) {
				continue;
			}
			return RequirementLocation{ set.id, i };
		}
	}
	return std::nullopt;
}
} // namespace application::community
