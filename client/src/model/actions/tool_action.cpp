#include "tool_action.h"

#include <map>

ToolAction tool_action_of(const std::string &item_id)
{
	static const std::map<std::string, ToolAction> ACTIONS = {
		{ "shovel", ToolAction::TILL },
		{ "watering_can", ToolAction::WATER },
		{ "pickaxe", ToolAction::MINE },
		{ "sword", ToolAction::ATTACK },
	};

	auto it = ACTIONS.find(item_id);
	if (it == ACTIONS.end())
		return ToolAction::NONE;
	return it->second;
}
