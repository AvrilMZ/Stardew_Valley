#include "server/domain/community/community_center.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/quality.h"
#include "server/core/types.h"

using core::EnemyId;
using core::MapId;
using core::PlayerId;
using domain::community::CommunityCenter;
using domain::community::CommunitySet;
using domain::community::EnemyDefeat;
using domain::community::KillCondition;
using domain::community::Requirement;
using domain::community::RequirementKind;
using domain::community::Reward;
using domain::community::RewardKind;
using domain::community::SetStatus;

namespace
{
constexpr PlayerId PLAYER_ONE{ 1 };
constexpr PlayerId PLAYER_TWO{ 2 };
const core::ItemId STRAWBERRY{ "strawberry" };

Requirement make_item_requirement(const core::ItemId &item_id,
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

Requirement make_gold_requirement(const std::int32_t amount)
{
	Requirement requirement;
	requirement.kind = RequirementKind::DonateGold;
	requirement.amount = amount;
	return requirement;
}

Requirement make_kill_requirement(const std::string &enemy_id,
				  const std::int32_t quantity,
				  const KillCondition condition)
{
	Requirement requirement;
	requirement.kind = RequirementKind::KillEnemy;
	requirement.enemy_id = enemy_id;
	requirement.quantity = quantity;
	requirement.condition = condition;
	return requirement;
}

Requirement make_survival_requirement(const std::string &enemy_id,
				      const std::int32_t quantity)
{
	Requirement requirement;
	requirement.kind = RequirementKind::SurviveEnemy;
	requirement.enemy_id = enemy_id;
	requirement.quantity = quantity;
	requirement.condition = KillCondition::NoDamageInRoom;
	return requirement;
}

CommunitySet make_set(std::string id, std::string name,
		      std::vector<Requirement> requirements)
{
	CommunitySet set;
	set.id = std::move(id);
	set.name = std::move(name);
	set.requirements = std::move(requirements);
	set.reward.kind = RewardKind::Gold;
	return set;
}

EnemyDefeat
make_defeat(const PlayerId player_id, const EnemyId enemy_id,
	    std::string enemy_type,
	    const std::optional<core::EnemyGroupId> group_id = std::nullopt,
	    const std::optional<EnemyId> partner_id = std::nullopt,
	    const std::int32_t cavern_level = 0)
{
	return EnemyDefeat{
		.player_id = player_id,
		.enemy_id = enemy_id,
		.enemy_type = std::move(enemy_type),
		.group_id = group_id,
		.partner_id = partner_id,
		.cavern_level = cavern_level,
	};
}

CommunityCenter make_single_item_center(const std::int32_t target)
{
	return CommunityCenter{
		{ make_set("crops", "Crops",
			   { make_item_requirement(STRAWBERRY, target) }) }
	};
}

void expect_invalid_center(std::vector<CommunitySet> sets)
{
	EXPECT_THROW((CommunityCenter{ std::move(sets) }),
		     std::invalid_argument);
}
} // namespace

// Comprueba que no se permitan sets con identificadores vacíos o duplicados.
TEST(CommunityCenterTest, RejectsInvalidSetDefinitions)
{
	expect_invalid_center(
		{ make_set("", "Empty", { make_gold_requirement(10) }) });

	expect_invalid_center(
		{ make_set("same", "One", { make_gold_requirement(10) }),
		  make_set("same", "Two", { make_gold_requirement(20) }) });

	expect_invalid_center({ make_set("empty", "Empty", {}) });

	expect_invalid_center({ make_set(
		"zero", "Zero", { make_item_requirement(STRAWBERRY, 0) }) });
}

// Comprueba que los requisitos de item acumulen progreso entre jugadores.
TEST(CommunityCenterTest, AccumulatesItemProgressAcrossPlayers)
{
	CommunityCenter center = make_single_item_center(3);

	EXPECT_EQ(center.add_progress(0, 0, 2), 2);
	EXPECT_FALSE(center.set_complete(0));
	EXPECT_EQ(center.add_progress(0, 0, 1), 1);

	auto status = center.status_of(0);
	ASSERT_TRUE(status.has_value());
	ASSERT_EQ(status->requirements.size(), 1U);
	EXPECT_EQ(status->requirements[0].current, 3);
	EXPECT_TRUE(status->requirements[0].complete);
	EXPECT_TRUE(status->complete);
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que el progreso se recorte al objetivo y no acepte valores no positivos.
TEST(CommunityCenterTest, ClampsItemProgressToTarget)
{
	CommunityCenter center = make_single_item_center(2);

	EXPECT_EQ(center.add_progress(0, 0, 10), 2);
	EXPECT_EQ(center.add_progress(0, 0, 1), 0);
	EXPECT_EQ(center.add_progress(0, 0, -1), 0);
	EXPECT_EQ(center.add_progress(5, 0, 1), 0);
	EXPECT_EQ(center.add_progress(0, 5, 1), 0);
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que las donaciones de oro usen el campo amount como objetivo.
TEST(CommunityCenterTest, AccumulatesGoldDonations)
{
	CommunityCenter center{ { make_set("money", "Money",
					   { make_gold_requirement(100) }) } };

	EXPECT_EQ(center.add_progress(0, 0, 60), 60);
	EXPECT_EQ(center.add_progress(0, 0, 40), 40);
	EXPECT_EQ(center.add_progress(0, 0, 1), 0);
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que sólo las muertes en salas consecutivas avancen el requisito.
TEST(CommunityCenterTest, RequiresConsecutiveRoomsForSkeletons)
{
	CommunityCenter center{ { make_set(
		"combat", "Combat",
		{ make_kill_requirement("skeleton", 3,
					KillCondition::ConsecutiveRooms) }) } };

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 1 },
					       "skeleton", std::nullopt,
					       std::nullopt, 1));
	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 2 },
					       "skeleton", std::nullopt,
					       std::nullopt, 2));
	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 3 },
					       "skeleton", std::nullopt,
					       std::nullopt, 4));

	auto status = center.status_of(0);
	ASSERT_TRUE(status.has_value());
	EXPECT_EQ(status->requirements[0].current, 2);
	EXPECT_FALSE(status->complete);

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 4 },
					       "skeleton", std::nullopt,
					       std::nullopt, 3));
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que la mejor racha de un jugador no se pierda cuando otro
// jugador empieza su propia racha desde cero.
TEST(CommunityCenterTest, KeepsConsecutiveProgressAcrossPlayers)
{
	CommunityCenter center{ { make_set(
		"combat", "Combat",
		{ make_kill_requirement("skeleton", 3,
					KillCondition::ConsecutiveRooms) }) } };

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 1 },
					       "skeleton", std::nullopt,
					       std::nullopt, 1));
	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 2 },
					       "skeleton", std::nullopt,
					       std::nullopt, 2));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 2);

	center.record_enemy_defeat(make_defeat(PLAYER_TWO, EnemyId{ 3 },
					       "skeleton", std::nullopt,
					       std::nullopt, 5));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 2);
	EXPECT_FALSE(center.set_complete(0));

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 4 },
					       "skeleton", std::nullopt,
					       std::nullopt, 3));
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que las muertes de otros enemigos no cuenten para el requisito.
TEST(CommunityCenterTest, IgnoresUnrelatedEnemyTypes)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_kill_requirement("skeleton", 1,
						   KillCondition::None) }) }
	};

	center.record_enemy_defeat(
		make_defeat(PLAYER_ONE, EnemyId{ 1 }, "orc"));
	EXPECT_FALSE(center.set_complete(0));

	center.record_enemy_defeat(
		make_defeat(PLAYER_ONE, EnemyId{ 2 }, "skeleton"));
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que una pareja de vampiros cuente una sola vez y que hagan falta
// dos parejas distintas.
TEST(CommunityCenterTest, CountsDistinctVampirePairs)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_kill_requirement("vampire_female", 2,
						   KillCondition::SamePair) }) }
	};

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 10 },
					       "vampire_female", std::nullopt,
					       EnemyId{ 20 }));
	center.record_enemy_defeat(make_defeat(PLAYER_TWO, EnemyId{ 20 },
					       "vampire_male", std::nullopt,
					       EnemyId{ 10 }));

	auto status = center.status_of(0);
	ASSERT_TRUE(status.has_value());
	EXPECT_EQ(status->requirements[0].current, 1);
	EXPECT_FALSE(status->complete);

	// Un vampiro sin pareja registrada no completa nada.
	center.record_enemy_defeat(
		make_defeat(PLAYER_ONE, EnemyId{ 30 }, "vampire_female"));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 1);

	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 11 },
					       "vampire_female", std::nullopt,
					       EnemyId{ 21 }));
	center.record_enemy_defeat(make_defeat(PLAYER_ONE, EnemyId{ 21 },
					       "vampire_male", std::nullopt,
					       EnemyId{ 11 }));
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que los orcos deban pertenecer al mismo grupo.
TEST(CommunityCenterTest, CountsOrcsFromTheSameGroup)
{
	CommunityCenter center{ { make_set(
		"combat", "Combat",
		{ make_kill_requirement("orc", 4,
					KillCondition::SameGroup) }) } };

	for (std::uint32_t id = 1; id <= 3; ++id) {
		center.record_enemy_defeat(
			make_defeat(PLAYER_ONE, EnemyId{ id }, "orc",
				    core::EnemyGroupId{ 100 }));
	}
	center.record_enemy_defeat(make_defeat(PLAYER_TWO, EnemyId{ 4 }, "orc",
					       core::EnemyGroupId{ 200 }));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 3);
	EXPECT_FALSE(center.set_complete(0));

	center.record_enemy_defeat(make_defeat(PLAYER_TWO, EnemyId{ 5 }, "orc",
					       core::EnemyGroupId{ 100 }));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 4);
	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que sobrevivir a una sala con calavera sin daño complete el set.
TEST(CommunityCenterTest, CompletesSurvivalWithoutDamage)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_survival_requirement("skull", 1) }) }
	};

	center.observe_player_room(PLAYER_ONE, MapId{ 1 }, false, true);
	center.observe_player_room(PLAYER_ONE, MapId{ 2 }, true, true);
	center.observe_player_room(PLAYER_ONE, MapId{ 3 }, false, true);

	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que recibir daño en la sala con calavera invalide la supervivencia.
TEST(CommunityCenterTest, DamagePreventsSurvivalCompletion)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_survival_requirement("skull", 1) }) }
	};

	center.observe_player_room(PLAYER_ONE, MapId{ 1 }, true, true);
	center.record_player_damage(PLAYER_ONE);
	center.observe_player_room(PLAYER_ONE, MapId{ 2 }, false, true);

	EXPECT_FALSE(center.set_complete(0));
	EXPECT_EQ(center.status_of(0)->requirements[0].current, 0);
}

// Comprueba que salir inconsciente de la sala no cuente como supervivencia.
TEST(CommunityCenterTest, UnconsciousPlayerDoesNotCompleteSurvival)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_survival_requirement("skull", 1) }) }
	};

	center.observe_player_room(PLAYER_ONE, MapId{ 1 }, true, true);
	center.observe_player_room(PLAYER_ONE, MapId{ 2 }, false, false);

	EXPECT_FALSE(center.set_complete(0));
}

// Comprueba que un requisito de supervivencia acumule varias salas.
TEST(CommunityCenterTest, AccumulatesMultipleSurvivedRooms)
{
	CommunityCenter center{
		{ make_set("combat", "Combat",
			   { make_survival_requirement("skull", 2) }) }
	};

	for (std::uint16_t room = 1; room <= 4; ++room) {
		center.observe_player_room(PLAYER_ONE, MapId{ room },
					   room % 2 == 1 ? true : false, true);
	}

	EXPECT_TRUE(center.set_complete(0));
}

// Comprueba que una recompensa sólo pueda reclamarse después de completar el
// set y una única vez.
TEST(CommunityCenterTest, ClaimsRewardsOnceWhenComplete)
{
	CommunityCenter center = make_single_item_center(1);

	EXPECT_FALSE(center.claim(0));
	EXPECT_FALSE(center.set_claimed(0));

	(void)center.add_progress(0, 0, 1);
	ASSERT_TRUE(center.set_complete(0));

	EXPECT_TRUE(center.claim(0));
	EXPECT_TRUE(center.set_claimed(0));
	EXPECT_FALSE(center.claim(0));
	EXPECT_FALSE(center.claim(99));
}

// Comprueba las consultas de sets y los indicadores globales de la partida.
TEST(CommunityCenterTest, ExposesSetLookupAndGlobalState)
{
	CommunityCenter center{ {
		make_set("one", "One",
			 { make_item_requirement(STRAWBERRY, 1) }),
		make_set("two", "Two", { make_gold_requirement(50) }),
	} };

	ASSERT_EQ(center.size(), 2U);
	ASSERT_NE(center.find("one"), nullptr);
	EXPECT_EQ(center.find("one")->name, "One");
	EXPECT_EQ(center.find("missing"), nullptr);
	ASSERT_TRUE(center.index_of("two").has_value());
	EXPECT_EQ(*center.index_of("two"), 1U);
	EXPECT_FALSE(center.index_of("missing").has_value());
	EXPECT_FALSE(center.status_of(9).has_value());

	EXPECT_FALSE(center.all_complete());
	(void)center.add_progress(0, 0, 1);
	EXPECT_FALSE(center.all_complete());
	(void)center.add_progress(1, 0, 50);
	EXPECT_TRUE(center.all_complete());
	EXPECT_FALSE(center.all_claimed());

	ASSERT_TRUE(center.claim(0));
	EXPECT_FALSE(center.all_claimed());
	ASSERT_TRUE(center.claim(1));
	EXPECT_TRUE(center.all_claimed());

	const std::vector<SetStatus> statuses = center.statuses();
	ASSERT_EQ(statuses.size(), 2U);
	EXPECT_EQ(statuses[0].definition->id, "one");
	EXPECT_TRUE(statuses[0].complete);
	EXPECT_TRUE(statuses[0].claimed);
	EXPECT_EQ(statuses[1].definition->id, "two");
}
