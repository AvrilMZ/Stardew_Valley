#include "server/application/community/community_center_service.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "common/quality.h"
#include "server/application/enemy/i_combat_event_listener.h"
#include "server/application/item/item_registry.h"
#include "server/core/types.h"
#include "server/domain/community/community_set.h"
#include "server/domain/config/game_config.h"
#include "server/domain/inventory/inventory_slot.h"
#include "server/domain/item/item.h"
#include "server/domain/player/player.h"
#include "tests/server/support/fake_player_manager.h"
#include "tests/server/support/test_character.h"

using application::community::CommunityActionResult;
using application::community::CommunityActionStatus;
using application::community::CommunityCenterService;
using application::community::IMarketBonusReceiver;
using domain::community::EnemyDefeat;
using application::item::ItemRegistry;
using core::PlayerId;
using domain::community::AnimalReward;
using domain::community::CommunitySet;
using domain::community::KillCondition;
using domain::community::Requirement;
using domain::community::RequirementKind;
using domain::community::Reward;
using domain::community::RewardKind;
using domain::config::GameConfig;
using domain::item::Item;
using domain::item::ItemCategory;
using domain::player::Player;
using domain::player::Vitals;

namespace
{
constexpr PlayerId PLAYER_ONE{ 1 };
constexpr PlayerId PLAYER_TWO{ 2 };

const core::ItemId STRAWBERRY{ "strawberry" };
const core::ItemId STRAWBERRY_SEED{ "strawberry_seed" };
const core::ItemId POTATO_SEED{ "potato_seed" };
const core::ItemId COW{ "cow" };
const core::ItemId CHICKEN{ "chicken" };
const core::AnimalId COW_ANIMAL{ "cow" };
const core::AnimalId CHICKEN_ANIMAL{ "chicken" };

Item make_item(const core::ItemId &id, std::string name,
	       const ItemCategory category)
{
	Item item;
	item.id = id;
	item.name = std::move(name);
	item.category = category;
	return item;
}

std::vector<Item> make_items()
{
	return {
		make_item(STRAWBERRY, "Strawberry", ItemCategory::Crop),
		make_item(STRAWBERRY_SEED, "Strawberry Seed",
			  ItemCategory::Seed),
		make_item(POTATO_SEED, "Potato Seed", ItemCategory::Seed),
		make_item(COW, "Cow", ItemCategory::Animal),
		make_item(CHICKEN, "Chicken", ItemCategory::Animal),
	};
}

GameConfig make_config()
{
	GameConfig config;
	config.animals["cow"] = GameConfig::AnimalStats{
		.max_per_farm = 1,
		.production_days = 1,
	};
	config.animals["chicken"] = GameConfig::AnimalStats{
		.max_per_farm = 2,
		.production_days = 1,
	};
	config.prices.animals["cow"] = { 80, 40 };
	config.prices.animals["chicken"] = { 20, 10 };
	return config;
}

Requirement item_requirement(const core::ItemId &item_id,
			     const std::int32_t quantity,
			     const Quality quality = Quality::BASE)
{
	Requirement requirement;
	requirement.kind = RequirementKind::Item;
	requirement.item_id = item_id;
	requirement.quantity = quantity;
	requirement.min_quality = quality;
	return requirement;
}

Requirement gold_requirement(const std::int32_t amount)
{
	Requirement requirement;
	requirement.kind = RequirementKind::DonateGold;
	requirement.amount = amount;
	return requirement;
}

Requirement
kill_requirement(const std::string &enemy_id, const std::int32_t quantity,
		 const KillCondition condition = KillCondition::None)
{
	Requirement requirement;
	requirement.kind = RequirementKind::KillEnemy;
	requirement.enemy_id = enemy_id;
	requirement.quantity = quantity;
	requirement.condition = condition;
	return requirement;
}

Reward gold_reward(const std::int32_t amount)
{
	Reward reward;
	reward.kind = RewardKind::Gold;
	reward.amount = amount;
	return reward;
}

CommunitySet make_set(std::string id, std::string name,
		      std::vector<Requirement> requirements, Reward reward)
{
	CommunitySet set;
	set.id = std::move(id);
	set.name = std::move(name);
	set.requirements = std::move(requirements);
	set.reward = reward;
	return set;
}

CommunitySet item_set(std::string id, const std::int32_t target,
		      const std::int32_t gold = 0)
{
	return make_set(std::move(id), "Items",
			{ item_requirement(STRAWBERRY, target) },
			gold_reward(gold));
}

void add_item(Player &player, const core::ItemId &item_id,
	      const std::uint16_t quantity,
	      const Quality quality = Quality::BASE)
{
	const std::uint16_t remaining = player.get_inventory().add(
		domain::item::ItemStack{ item_id, quantity, quality }, 50);
	ASSERT_EQ(remaining, 0);
}

class FakeMarketBonus final : public IMarketBonusReceiver {
    public:
	void apply_next_day_bonus(const double discount,
				  const double sell_bonus) override
	{
		last_discount = discount;
		last_sell_bonus = sell_bonus;
		++calls;
	}

	double last_discount{ -1.0 };
	double last_sell_bonus{ -1.0 };
	int calls{ 0 };
};

struct CommunityFixture {
	tests::FakePlayerManager players;
	ItemRegistry items{ make_items() };
	GameConfig config{ make_config() };
	std::unique_ptr<CommunityCenterService> service;
	Player *first{ nullptr };
	Player *second{ nullptr };

	explicit CommunityFixture(std::vector<CommunitySet> sets)
	{
		service = std::make_unique<CommunityCenterService>(
			players, items, std::move(sets), config);
		first = &players.add(PLAYER_ONE, "First");
		second = &players.add(PLAYER_TWO, "Second");
	}

	[[nodiscard]] CommunityActionResult
	deposit(const PlayerId player_id, const std::string &set_id,
		const std::size_t requirement_index,
		const std::uint16_t quantity,
		const Quality quality = Quality::BASE)
	{
		return service->deposit_item(player_id, set_id,
					     requirement_index, quantity,
					     quality);
	}

	[[nodiscard]] CommunityActionResult
	deposit(const PlayerId player_id, const std::string &set_id,
		const std::size_t requirement_index, const std::int32_t amount)
	{
		return service->deposit_gold(player_id, set_id,
					     requirement_index, amount);
	}
};
} // namespace

// Comprueba que los depósitos de distintos jugadores compartan el progreso.
TEST(CommunityCenterServiceTest, SharesItemProgressBetweenPlayers)
{
	CommunityFixture fixture{ { item_set("crops", 3) } };
	add_item(*fixture.first, STRAWBERRY, 2);
	add_item(*fixture.second, STRAWBERRY, 1);

	const CommunityActionResult first =
		fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 2 });
	EXPECT_EQ(first.status, CommunityActionStatus::Ok);
	EXPECT_EQ(first.amount, 2);
	EXPECT_FALSE(first.set_completed);

	const CommunityActionResult second =
		fixture.deposit(PLAYER_TWO, "crops", 0, std::uint16_t{ 1 });
	EXPECT_EQ(second.status, CommunityActionStatus::Ok);
	EXPECT_EQ(second.amount, 1);
	EXPECT_TRUE(second.set_completed);

	const auto status = fixture.service->center().status_of(0);
	ASSERT_TRUE(status.has_value());
	EXPECT_EQ(status->requirements[0].current, 3);
	EXPECT_TRUE(status->complete);
	EXPECT_EQ(fixture.first->get_inventory().count(STRAWBERRY), 0);
	EXPECT_EQ(fixture.second->get_inventory().count(STRAWBERRY), 0);
}

// Comprueba que sólo se donen unidades con la calidad mínima requerida.
TEST(CommunityCenterServiceTest, FiltersDepositsByMinimumQuality)
{
	CommunityFixture fixture{
		{ make_set("crops", "Crops",
			   { item_requirement(STRAWBERRY, 5, Quality::GOOD) },
			   gold_reward(0)) }
	};
	add_item(*fixture.first, STRAWBERRY, 2, Quality::GOOD);
	add_item(*fixture.first, STRAWBERRY, 3, Quality::BASE);

	const CommunityActionResult partial = fixture.deposit(
		PLAYER_ONE, "crops", 0, std::uint16_t{ 5 }, Quality::GOOD);
	EXPECT_EQ(partial.status, CommunityActionStatus::Ok);
	EXPECT_EQ(partial.amount, 2);
	EXPECT_EQ(fixture.first->get_inventory().count(STRAWBERRY), 3);

	const CommunityActionResult missing = fixture.deposit(
		PLAYER_ONE, "crops", 0, std::uint16_t{ 1 }, Quality::GOOD);
	EXPECT_EQ(missing.status, CommunityActionStatus::NotEnoughItems);
	EXPECT_EQ(fixture.first->get_inventory().count(STRAWBERRY), 3);
}

// Comprueba que no se retire más inventario del necesario para completar el
// requisito.
TEST(CommunityCenterServiceTest, ClampsDepositToRemainingTarget)
{
	CommunityFixture fixture{ { item_set("crops", 2) } };
	add_item(*fixture.first, STRAWBERRY, 5);

	const CommunityActionResult result =
		fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 4 });

	EXPECT_EQ(result.status, CommunityActionStatus::Ok);
	EXPECT_EQ(result.amount, 2);
	EXPECT_TRUE(result.set_completed);
	EXPECT_EQ(fixture.first->get_inventory().count(STRAWBERRY), 3);
}

// Comprueba que las donaciones de oro se acumulen y descuenten del jugador.
TEST(CommunityCenterServiceTest, SharesGoldDonationsBetweenPlayers)
{
	CommunityFixture fixture{ { make_set("money", "Money",
					     { gold_requirement(100) },
					     gold_reward(0)) } };
	fixture.first->set_gold(60);
	fixture.second->set_gold(50);

	const CommunityActionResult first =
		fixture.deposit(PLAYER_ONE, "money", 0, std::int32_t{ 100 });
	EXPECT_EQ(first.status, CommunityActionStatus::Ok);
	EXPECT_EQ(first.amount, 60);
	EXPECT_EQ(fixture.first->get_gold(), 0);
	EXPECT_FALSE(first.set_completed);

	const CommunityActionResult second =
		fixture.deposit(PLAYER_TWO, "money", 0, std::int32_t{ 100 });
	EXPECT_EQ(second.status, CommunityActionStatus::Ok);
	EXPECT_EQ(second.amount, 40);
	EXPECT_EQ(fixture.second->get_gold(), 10);
	EXPECT_TRUE(second.set_completed);
}

// Comprueba que las recompensas de oro se entreguen a todos los jugadores.
TEST(CommunityCenterServiceTest, GrantsGoldRewardToEveryPlayer)
{
	CommunityFixture fixture{ { item_set("crops", 1, 500),
				    item_set("other", 1, 0) } };
	fixture.first->set_gold(100);
	fixture.second->set_gold(100);
	add_item(*fixture.first, STRAWBERRY, 1);
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	const CommunityActionResult result =
		fixture.service->verify(PLAYER_ONE, "crops");

	EXPECT_EQ(result.status, CommunityActionStatus::Ok);
	EXPECT_TRUE(result.set_completed);
	EXPECT_FALSE(result.game_completed);
	EXPECT_EQ(fixture.first->get_gold(), 600);
	EXPECT_EQ(fixture.second->get_gold(), 600);
}

// Comprueba que la recompensa de semillas entregue la cantidad indicada a cada
// jugador.
TEST(CommunityCenterServiceTest, GrantsSeedRewardToEveryPlayer)
{
	Reward reward;
	reward.kind = RewardKind::Seeds;
	reward.seeds_each = 5;
	reward.seeds = { STRAWBERRY_SEED, POTATO_SEED };

	CommunityFixture fixture{
		{ make_set("crops", "Crops",
			   { item_requirement(STRAWBERRY, 1) }, reward) }
	};
	add_item(*fixture.first, STRAWBERRY, 1);
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "crops").status,
		  CommunityActionStatus::Ok);

	for (Player *player : { fixture.first, fixture.second }) {
		EXPECT_EQ(player->get_inventory().count(STRAWBERRY_SEED), 5);
		EXPECT_EQ(player->get_inventory().count(POTATO_SEED), 5);
	}
}

// Comprueba que las recompensas de animales respeten el límite de la granja y
// conviertan el excedente en oro.
TEST(CommunityCenterServiceTest, GrantsAnimalsAndFallsBackToGoldAtCap)
{
	Reward reward;
	reward.kind = RewardKind::Animals;
	reward.fallback_to_gold_if_at_cap = true;
	reward.animals = { AnimalReward{ COW_ANIMAL, 1 },
			   AnimalReward{ CHICKEN_ANIMAL, 2 } };

	CommunityFixture fixture{
		{ make_set("animal_products", "Animal Products",
			   { item_requirement(STRAWBERRY, 1) }, reward) }
	};
	add_item(*fixture.first, STRAWBERRY, 1);
	for (Player *player : { fixture.first, fixture.second }) {
		add_item(*player, CHICKEN, 2);
		player->set_gold(0);
	}
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "animal_products", 0,
				  std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "animal_products").status,
		  CommunityActionStatus::Ok);

	for (Player *player : { fixture.first, fixture.second }) {
		EXPECT_EQ(player->get_inventory().count(COW), 1);
		EXPECT_EQ(player->get_inventory().count(CHICKEN), 2);
		// Dos gallinas en el tope: cada una se convierte en 20 de oro.
		EXPECT_EQ(player->get_gold(), 40);
	}
}

// Comprueba que la recompensa de estadísticas aumente vida y energía máximas.
TEST(CommunityCenterServiceTest, GrantsStatsRewardToEveryPlayer)
{
	Reward reward;
	reward.kind = RewardKind::Stats;
	reward.health_pct = 0.25;
	reward.energy_pct = 0.25;

	CommunityFixture fixture{
		{ make_set("combat", "Combat",
			   { item_requirement(STRAWBERRY, 1) }, reward) }
	};
	add_item(*fixture.first, STRAWBERRY, 1);
	for (Player *player : { fixture.first, fixture.second }) {
		player->set_vitals(Vitals{
			.health = 90,
			.max_health = 100,
			.energy = 80,
			.max_energy = 100,
		});
	}
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "combat", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "combat").status,
		  CommunityActionStatus::Ok);

	for (Player *player : { fixture.first, fixture.second }) {
		EXPECT_EQ(player->get_max_health(), 125);
		EXPECT_EQ(player->get_health(), 115);
		EXPECT_EQ(player->get_max_energy(), 125);
		EXPECT_EQ(player->get_energy(), 105);
	}
}

// Comprueba que la recompensa de mercado se delegue al receptor configurado.
TEST(CommunityCenterServiceTest, SendsMarketBonusToReceiver)
{
	Reward reward;
	reward.kind = RewardKind::MarketBonus;
	reward.next_day_discount = 0.5;
	reward.next_day_sell_bonus = 2.0;

	CommunityFixture fixture{
		{ make_set("money", "Money",
			   { item_requirement(STRAWBERRY, 1) }, reward) }
	};
	FakeMarketBonus market;
	fixture.service->set_market_bonus_receiver(&market);
	add_item(*fixture.first, STRAWBERRY, 1);
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "money", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "money").status,
		  CommunityActionStatus::Ok);

	EXPECT_EQ(market.calls, 1);
	EXPECT_DOUBLE_EQ(market.last_discount, 0.5);
	EXPECT_DOUBLE_EQ(market.last_sell_bonus, 2.0);
}

// Comprueba que sólo el último set reclamado marque la partida como completada
// y dispare el callback una vez.
TEST(CommunityCenterServiceTest, NotifiesCompletionAfterLastSetIsClaimed)
{
	CommunityFixture fixture{ {
		item_set("first", 1, 10),
		item_set("second", 1, 10),
	} };
	int completions = 0;
	fixture.service->set_completion_handler(
		[&completions]() { ++completions; });

	add_item(*fixture.first, STRAWBERRY, 2);
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "first", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);
	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "second", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	const CommunityActionResult first =
		fixture.service->verify(PLAYER_ONE, "first");
	EXPECT_EQ(first.status, CommunityActionStatus::Ok);
	EXPECT_FALSE(first.game_completed);
	EXPECT_EQ(completions, 0);

	const CommunityActionResult second =
		fixture.service->verify(PLAYER_ONE, "second");
	EXPECT_EQ(second.status, CommunityActionStatus::Ok);
	EXPECT_TRUE(second.game_completed);
	EXPECT_EQ(completions, 1);
	EXPECT_TRUE(fixture.service->all_complete());
	EXPECT_TRUE(fixture.service->all_claimed());
}

// Comprueba que el cheat de completar un set entregue su recompensa y lo marque
// como reclamado, sin permitir cobrarla dos veces.
TEST(CommunityCenterServiceTest, ForceCompleteGrantsRewardOnceAndClaimsSet)
{
	CommunityFixture fixture{ {
		item_set("crops", 1, 500),
		item_set("other", 1, 300),
	} };
	fixture.first->set_gold(100);
	fixture.second->set_gold(100);

	fixture.service->force_complete("crops");

	EXPECT_TRUE(fixture.service->center().set_complete(0));
	EXPECT_TRUE(fixture.service->center().set_claimed(0));
	EXPECT_FALSE(fixture.service->center().set_complete(1));
	EXPECT_FALSE(fixture.service->center().set_claimed(1));
	EXPECT_EQ(fixture.first->get_gold(), 600);
	EXPECT_EQ(fixture.second->get_gold(), 600);

	fixture.service->force_complete("crops");
	fixture.service->force_complete("unknown");
	EXPECT_EQ(fixture.first->get_gold(), 600);
	EXPECT_EQ(fixture.second->get_gold(), 600);
}

// Comprueba que el cheat global entregue todas las recompensas y avise una
// sola vez de la finalización de la partida.
TEST(CommunityCenterServiceTest, ForceCompleteAllGrantsAllRewardsAndNotifiesOnce)
{
	CommunityFixture fixture{ {
		item_set("crops", 1, 500),
		item_set("other", 1, 300),
	} };
	int completions = 0;
	fixture.service->set_completion_handler(
		[&completions]() { ++completions; });
	fixture.first->set_gold(100);
	fixture.second->set_gold(100);

	fixture.service->force_complete_all();

	EXPECT_TRUE(fixture.service->all_complete());
	EXPECT_TRUE(fixture.service->all_claimed());
	EXPECT_EQ(fixture.first->get_gold(), 900);
	EXPECT_EQ(fixture.second->get_gold(), 900);
	EXPECT_EQ(completions, 1);
}

// Comprueba que las muertes de enemigos notificadas al servicio avancen los
// requisitos de combate.
TEST(CommunityCenterServiceTest, RecordsCombatKills)
{
	CommunityFixture fixture{ { make_set(
		"combat", "Combat", { kill_requirement("skeleton", 1) },
		gold_reward(0)) } };

	fixture.service->on_enemy_killed(EnemyDefeat{
		.player_id = PLAYER_ONE,
		.enemy_id = core::EnemyId{ 7 },
		.enemy_type = "skeleton",
		.cavern_level = 2,
	});

	EXPECT_TRUE(fixture.service->center().set_complete(0));
}

// Comprueba que las acciones rechacen jugadores, sets y requisitos inválidos.
TEST(CommunityCenterServiceTest, RejectsInvalidRequests)
{
	CommunityFixture fixture{ { item_set("crops", 1),
				    make_set("money", "Money",
					     { gold_requirement(10) },
					     gold_reward(0)) } };
	add_item(*fixture.first, STRAWBERRY, 1);

	EXPECT_EQ(fixture.service
			  ->deposit_item(PlayerId{ 99 }, "crops", 0, 1,
					 Quality::BASE)
			  .status,
		  CommunityActionStatus::UnknownPlayer);
	EXPECT_EQ(fixture.service
			  ->deposit_item(PLAYER_ONE, "missing", 0, 1,
					 Quality::BASE)
			  .status,
		  CommunityActionStatus::UnknownSet);
	EXPECT_EQ(fixture.service
			  ->deposit_item(PLAYER_ONE, "crops", 9, 1,
					 Quality::BASE)
			  .status,
		  CommunityActionStatus::UnknownRequirement);
	EXPECT_EQ(fixture.service
			  ->deposit_item(PLAYER_ONE, "crops", 0, 0,
					 Quality::BASE)
			  .status,
		  CommunityActionStatus::InvalidAmount);
	EXPECT_EQ(fixture.service
			  ->deposit_item(PLAYER_ONE, "money", 0, 1,
					 Quality::BASE)
			  .status,
		  CommunityActionStatus::WrongRequirementKind);
	EXPECT_EQ(
		fixture.service->deposit_gold(PLAYER_ONE, "crops", 0, 10).status,
		CommunityActionStatus::WrongRequirementKind);
	EXPECT_EQ(
		fixture.service->deposit_gold(PLAYER_ONE, "money", 0, 0).status,
		CommunityActionStatus::InvalidAmount);
	EXPECT_EQ(
		fixture.service->deposit_gold(PLAYER_ONE, "money", 0, 10).status,
		CommunityActionStatus::NotEnoughGold);
	EXPECT_EQ(fixture.service->verify(PlayerId{ 99 }, "crops").status,
		  CommunityActionStatus::UnknownPlayer);
	EXPECT_EQ(fixture.service->verify(PLAYER_ONE, "missing").status,
		  CommunityActionStatus::UnknownSet);
	EXPECT_EQ(fixture.service->verify(PLAYER_ONE, "crops").status,
		  CommunityActionStatus::SetNotComplete);
}

// Comprueba que no se vuelva a donar a un requisito completo ni a un set ya
// reclamado.
TEST(CommunityCenterServiceTest, RejectsDepositsToCompletedOrClaimedSets)
{
	CommunityFixture fixture{ { item_set("crops", 1, 10) } };
	add_item(*fixture.first, STRAWBERRY, 2);

	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);
	EXPECT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::RequirementComplete);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "crops").status,
		  CommunityActionStatus::Ok);
	EXPECT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::AlreadyClaimed);
	EXPECT_EQ(fixture.service->verify(PLAYER_ONE, "crops").status,
		  CommunityActionStatus::AlreadyClaimed);
}

// Comprueba que el resumen de estado incluya el progreso y los marcadores de
// completo y reclamado.
TEST(CommunityCenterServiceTest, BuildsReadableStatusText)
{
	CommunityFixture fixture{ { make_set("crops", "Crops",
					     { item_requirement(STRAWBERRY, 1),
					       gold_requirement(10) },
					     gold_reward(0)) } };
	add_item(*fixture.first, STRAWBERRY, 1);
	fixture.first->set_gold(10);

	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "crops", 0, std::uint16_t{ 1 })
			  .status,
		  CommunityActionStatus::Ok);

	std::string text = fixture.service->status_text();
	EXPECT_NE(text.find("Community Center"), std::string::npos);
	EXPECT_NE(text.find("Crops (1/2)"), std::string::npos);
	EXPECT_NE(text.find("strawberry (base): 1/1 [ok]"), std::string::npos);
	EXPECT_NE(text.find("gold: 0/10"), std::string::npos);

	ASSERT_EQ(fixture.deposit(PLAYER_ONE, "crops", 1, std::int32_t{ 10 })
			  .status,
		  CommunityActionStatus::Ok);
	text = fixture.service->status_text();
	EXPECT_NE(text.find("Crops (2/2) [completed]"), std::string::npos);

	ASSERT_EQ(fixture.service->verify(PLAYER_ONE, "crops").status,
		  CommunityActionStatus::Ok);
	text = fixture.service->status_text();
	EXPECT_NE(text.find("Crops (2/2) [claimed]"), std::string::npos);
}
