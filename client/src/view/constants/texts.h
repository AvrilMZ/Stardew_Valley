#ifndef __VIEW_CONSTANTS_TEXTS_H__
#define __VIEW_CONSTANTS_TEXTS_H__

#include <map>
#include <string>

#include "common/community_kill_condition.h"
#include "client/src/model/menu_state.h"

// Texts of the dialogs, the community center, the menu and the settings.

namespace ModalText
{
inline const std::string GIFT_TITLE = "Gift";
// Goes between the name of the sender and the item.
inline const std::string GIFT_BODY = " wants to give you ";
inline const std::string GAME_COMPLETED_TITLE = "Congratulations!";
inline const std::string GAME_COMPLETED_BODY =
	"You completed the community center!";
inline const std::string SLEEP_TITLE = "Go to sleep?";
inline const std::string SLEEP_BODY = "The day ends when everyone is asleep";
inline const std::string CODE_TITLE = "Invite code: ";
// Shown below the code once the copy button is clicked.
inline const std::string CODE_COPIED = "Code copied to clipboard!";
} // namespace ModalText

namespace SleepText
{
inline const std::string WAITING = "Waiting for other players...";
} // namespace SleepText

namespace CommunityText
{
inline const std::string TITLE = "Community Center";
// Shown until the server sends the sets, when the player visits the center.
inline const std::string NO_DATA =
	"Visit the community center to see the bundles";
// Nothing is shown: the grey icons already say what is missing. A set that
// is ready shows the claim button instead.
inline const std::string IN_PROGRESS = "";
inline const std::string CLAIMED = "Claimed";
inline const std::string CLAIM = "Claim";
// Shown next to the progress of the combat requirements. Short, so the line
// still fits with the claim button.
inline const std::map<CommunityKillCondition, std::string> CONDITIONS = {
	{ CommunityKillCondition::None, "" },
	{ CommunityKillCondition::ConsecutiveRooms, "in a row" },
	{ CommunityKillCondition::SamePair, "pair" },
	{ CommunityKillCondition::SameGroup, "group" },
	{ CommunityKillCondition::NoDamageInRoom, "no hit" },
};
} // namespace CommunityText

namespace MenuText
{
inline const std::string TITLE = "Menu";
// Text of each button.
inline const std::map<MenuOption, std::string> OPTIONS = {
	{ MenuOption::SETTINGS, "Settings" },
	{ MenuOption::MULTIPLAYER_CODE, "Multiplayer code" },
	{ MenuOption::EXIT, "Exit game" },
};
} // namespace MenuText

namespace SettingsText
{
inline const std::string TITLE = "Settings";
// Name of each volume row.
inline const std::string MUSIC = "Music";
inline const std::string EFFECTS = "Sound";
// Buttons at each side of the value.
inline const std::string LOWER = "-";
inline const std::string RAISE = "+";
inline const std::string PERCENT = "%";
} // namespace SettingsText

#endif // __VIEW_CONSTANTS_TEXTS_H__
