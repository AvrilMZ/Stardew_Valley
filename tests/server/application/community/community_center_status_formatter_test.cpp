#include "server/application/community/community_center_status_formatter.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using application::community::CommunityCenterStatusFormatter;
using domain::community::CommunitySet;
using domain::community::KillCondition;
using domain::community::Requirement;
using domain::community::RequirementKind;
using domain::community::RequirementStatus;
using domain::community::SetStatus;

namespace
{
Requirement item_requirement(const core::ItemId &id, const Quality quality,
			     const std::int32_t target)
{
	return Requirement{ .kind = RequirementKind::Item,
			    .item_id = id,
			    .min_quality = quality,
			    .quantity = target,
			    .amount = 0,
			    .enemy_id = {},
			    .condition = KillCondition::None };
}

Requirement combat_requirement(const RequirementKind kind,
			       const std::string &enemy,
			       const KillCondition condition)
{
	return Requirement{ .kind = kind,
			    .item_id = {},
			    .min_quality = Quality::BASE,
			    .quantity = 0,
			    .amount = 0,
			    .enemy_id = enemy,
			    .condition = condition };
}
} // namespace

// Comprueba que el resumen incluye el progreso de los requisitos de item.
TEST(CommunityCenterStatusFormatterTest, FormatsItemProgress)
{
	const Requirement requirement = item_requirement(
		core::ItemId{ "potato" }, Quality::GOOD, 5);
	const CommunitySet set{ "crops", "Crops", { requirement }, {} };
	const std::vector<SetStatus> statuses{
		{ &set, false, false, { { &requirement, 2, 5, false } } }
	};

	EXPECT_EQ(CommunityCenterStatusFormatter{}.format(statuses),
		  "Community Center\nCrops (0/1)\n  - potato (good): 2/5");
}

// Comprueba que se marcan los requisitos listos, los sets completos y los reclamados.
TEST(CommunityCenterStatusFormatterTest, MarksCompletedAndClaimed)
{
	const Requirement requirement = item_requirement(
		core::ItemId{ "potato" }, Quality::BASE, 2);
	const CommunitySet set{ "crops", "Crops", { requirement }, {} };
	const std::vector<SetStatus> completed{
		{ &set, true, false, { { &requirement, 2, 2, true } } }
	};
	const std::vector<SetStatus> claimed{
		{ &set, true, true, { { &requirement, 2, 2, true } } }
	};

	const auto formatter = CommunityCenterStatusFormatter{};
	EXPECT_EQ(formatter.format(completed),
		  "Community Center\nCrops (1/1) [completed]"
		  "\n  - potato (base): 2/2 [ok]");
	EXPECT_EQ(formatter.format(claimed),
		  "Community Center\nCrops (1/1) [claimed]"
		  "\n  - potato (base): 2/2 [ok]");
}

// Comprueba que cada tipo de requisito y condición de combate se describe correctamente.
TEST(CommunityCenterStatusFormatterTest, FormatsEveryRequirementKind)
{
	const Requirement gold{ .kind = RequirementKind::DonateGold,
				.item_id = {},
				.min_quality = Quality::BASE,
				.quantity = 0,
				.amount = 100,
				.enemy_id = {},
				.condition = KillCondition::None };
	const Requirement skeleton = combat_requirement(
		RequirementKind::KillEnemy, "skeleton",
		KillCondition::ConsecutiveRooms);
	const Requirement vampire = combat_requirement(
		RequirementKind::KillEnemy, "vampire", KillCondition::SamePair);
	const Requirement orc = combat_requirement(
		RequirementKind::KillEnemy, "orc", KillCondition::SameGroup);
	const Requirement skull = combat_requirement(
		RequirementKind::SurviveEnemy, "skull",
		KillCondition::NoDamageInRoom);
	const CommunitySet set{ "quests", "Quests",
				{ gold, skeleton, vampire, orc, skull }, {} };
	const std::vector<SetStatus> statuses{ { &set, false, false,
						 {
							 { &gold, 50, 100, false },
							 { &skeleton, 1, 3, false },
							 { &vampire, 0, 1, false },
							 { &orc, 0, 2, false },
							 { &skull, 0, 1, false },
						 } } };

	EXPECT_EQ(CommunityCenterStatusFormatter{}.format(statuses),
		  "Community Center\nQuests (0/5)"
		  "\n  - gold: 50/100"
		  "\n  - skeleton in consecutive rooms: 1/3"
		  "\n  - vampire from the same pair: 0/1"
		  "\n  - orc from the same group: 0/2"
		  "\n  - survive skull without taking damage: 0/1");
}

// Comprueba que no se incluyan definiciones nulas y que un resumen vacío siga siendo válido.
TEST(CommunityCenterStatusFormatterTest, SkipsNullDefinitions)
{
	const auto formatter = CommunityCenterStatusFormatter{};
	EXPECT_EQ(formatter.format({}), "Community Center");

	const std::vector<SetStatus> statuses{
		{ nullptr, true, true, {} },
		{ nullptr, false, false, { { nullptr, 0, 0, false } } }
	};
	EXPECT_EQ(formatter.format(statuses), "Community Center");
}
