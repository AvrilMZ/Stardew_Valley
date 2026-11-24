#include "community_center_status_formatter.h"

#include <sstream>
#include <string_view>

#include "common/quality.h"

namespace application::community
{
std::string CommunityCenterStatusFormatter::condition_name(
	const domain::community::KillCondition condition) const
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

std::string CommunityCenterStatusFormatter::format(
	const std::vector<domain::community::SetStatus> &statuses) const
{
	std::ostringstream text;
	text << "Community Center";

	for (const domain::community::SetStatus &status : statuses) {
		if (status.definition != nullptr) {
			append_set(text, status);
		}
	}

	return text.str();
}

void CommunityCenterStatusFormatter::append_set(
	std::ostream &text, const domain::community::SetStatus &status) const
{
	std::size_t completed = 0;
	for (const domain::community::RequirementStatus &requirement :
	     status.requirements) {
		if (requirement.complete) {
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
		if (requirement.definition != nullptr) {
			append_requirement(text, requirement);
		}
	}
}

void CommunityCenterStatusFormatter::append_requirement(
	std::ostream &text,
	const domain::community::RequirementStatus &requirement) const
{
	const domain::community::Requirement &definition =
		*requirement.definition;
	text << "\n  - ";
	switch (definition.kind) {
	case domain::community::RequirementKind::Item:
		text << definition.item_id.value() << " ("
		     << QualityUtils::quality_name(definition.min_quality)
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

	if (definition.kind == domain::community::RequirementKind::KillEnemy ||
	    definition.kind ==
		    domain::community::RequirementKind::SurviveEnemy) {
		const std::string condition =
			condition_name(definition.condition);
		if (!condition.empty()) {
			text << " " << condition;
		}
	}

	text << ": " << requirement.current << "/" << requirement.target;
	if (requirement.complete) {
		text << " [ok]";
	}
}
} // namespace application::community
