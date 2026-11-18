#ifndef __TOOL_ACTION_H__
#define __TOOL_ACTION_H__

#include <cstdint>
#include <string>

enum class ToolAction : uint8_t { NONE, TILL, WATER, MINE, ATTACK };

// NONE if item can't be animated
ToolAction tool_action_of(const std::string &item_id);

#endif //__TOOL_ACTION_H__
