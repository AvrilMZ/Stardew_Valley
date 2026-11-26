#ifndef STARDEW_VALLEY_SOUND_CONSTANTS_H
#define STARDEW_VALLEY_SOUND_CONSTANTS_H

#include <string>
#include <vector>

namespace SoundSheets
{
// Actions: clicks, farming and other game feedback.
inline const std::string FIREBALL = "sounds/actions/fireball.wav";
inline const std::string STARDROP =
	"sounds/actions/stardrop.wav"; // Win de game
inline const std::string BIG_DESELECT =
	"sounds/actions/bigDeSelect.wav"; // TODO: Para cerrar la pestana de config in-game
inline const std::string BIG_SELECT =
	"sounds/actions/bigSelect.wav"; // TODO: Para abrir la pestana de config in-game
inline const std::string COIN = "sounds/actions/coin.wav";
inline const std::string DEATH = "sounds/actions/death.wav";
inline const std::string DIALOGUE_CHARACTER =
	"sounds/actions/dialogueCharacter.wav";
inline const std::string GIVE_GIFT = "sounds/actions/give_gift.wav";
inline const std::string GLUG = "sounds/actions/glug.wav";
inline const std::string GRASSY_STEP = "sounds/actions/grassyStep.wav";
inline const std::string HAMMER = "sounds/actions/hammer.wav";
inline const std::string HARVEST = "sounds/actions/harvest.wav";
inline const std::string HIT_ENEMY = "sounds/actions/hitEnemy.wav";
inline const std::string HEAL = "sounds/actions/healSound.wav";
inline const std::string HOE_HIT = "sounds/actions/hoeHit.wav";
inline const std::string OPEN_CHEST = "sounds/actions/openChest.wav";
inline const std::string PURCHASE_CLICK = "sounds/actions/purchaseClick.wav";
inline const std::string QUEST_COMPLETE = "sounds/actions/questcomplete.wav";
inline const std::string SANDY_STEP = "sounds/actions/sandyStep.wav";
inline const std::string SELL = "sounds/actions/sell.wav";
inline const std::string SMALL_SELECT =
	"sounds/actions/smallSelect.wav"; // TODO: Usar para mover items entre inventarios
inline const std::string STONE_STEP = "sounds/actions/stoneStep.wav";
inline const std::string TOOL_SWAP = "sounds/actions/toolSwap.wav";
inline const std::string WOODY_STEP = "sounds/actions/woodyStep.wav";

// Ambience: background tracks.
inline const std::string DARK_CAVE = "sounds/ambience/dark_cave.wav";
inline const std::string SPRING_DAY = "sounds/ambience/spring_day.wav";

// Characters: animals and enemies.
inline const std::string CHICKEN_BAWK_1 = "sounds/characters/chicken_bawk1.wav";
inline const std::string CHICKEN_BAWK_2 = "sounds/characters/chicken_bawk2.wav";
inline const std::string CHICKEN_CLUCK = "sounds/characters/chicken_cluck.wav";
inline const std::string COW_MOO_1 = "sounds/characters/cow_moo1.wav";
inline const std::string COW_MOO_2 = "sounds/characters/cow_moo2.wav";
inline const std::string COW_MOO_3 = "sounds/characters/cow_moo3.wav";
inline const std::string MONSTER_DEAD = "sounds/characters/monsterdead.wav";
inline const std::string SKELETON_DIE = "sounds/characters/skeletonDie.wav";
inline const std::string SKELETON_HIT = "sounds/characters/skeletonHit.wav";
inline const std::string SKELETON_STEP = "sounds/characters/skeletonStep.wav";
} // namespace SoundSheets

// Groups of sounds for each event. SoundManager plays them in rotation, so
// events with several samples don't always sound identical.
namespace SoundEvents
{
inline const std::vector<std::string> FIREBALL = { SoundSheets::FIREBALL };
inline const std::vector<std::string> STARDROP = { SoundSheets::STARDROP };
inline const std::vector<std::string> COIN = { SoundSheets::COIN };
inline const std::vector<std::string> DEATH = { SoundSheets::DEATH };
inline const std::vector<std::string> DIALOGUE = {
	SoundSheets::DIALOGUE_CHARACTER,
};

// Animal calls and enemy feedback.
inline const std::vector<std::string> CHICKEN = {
	SoundSheets::CHICKEN_BAWK_1,
	SoundSheets::CHICKEN_BAWK_2,
	SoundSheets::CHICKEN_CLUCK,
};
inline const std::vector<std::string> COW = { SoundSheets::COW_MOO_1,
					       SoundSheets::COW_MOO_2,
					       SoundSheets::COW_MOO_3 };
inline const std::vector<std::string> SKELETON_STEP = {
	SoundSheets::SKELETON_STEP,
};
inline const std::vector<std::string> SKELETON_HIT = {
	SoundSheets::SKELETON_HIT,
};
inline const std::vector<std::string> MONSTER_DEAD = {
	SoundSheets::MONSTER_DEAD,
};
inline const std::vector<std::string> SKELETON_DIE = {
	SoundSheets::SKELETON_DIE,
};
inline const std::vector<std::string> GIFT = { SoundSheets::GIVE_GIFT };
inline const std::vector<std::string> GLUG = { SoundSheets::GLUG };
inline const std::vector<std::string> GRASSY_STEP = {
	SoundSheets::GRASSY_STEP,
};
inline const std::vector<std::string> HAMMER = { SoundSheets::HAMMER };
inline const std::vector<std::string> HARVEST = { SoundSheets::HARVEST };
inline const std::vector<std::string> HEAL = { SoundSheets::HEAL };
inline const std::vector<std::string> HIT_ENEMY = { SoundSheets::HIT_ENEMY };
inline const std::vector<std::string> HOE_HIT = { SoundSheets::HOE_HIT };
inline const std::vector<std::string> OPEN_CHEST = { SoundSheets::OPEN_CHEST };
inline const std::vector<std::string> PURCHASE = {
	SoundSheets::PURCHASE_CLICK,
};
inline const std::vector<std::string> QUEST_COMPLETE = {
	SoundSheets::QUEST_COMPLETE,
};
inline const std::vector<std::string> SELL = { SoundSheets::SELL };

// Footsteps depend on the terrain under the player.
inline const std::vector<std::string> SANDY_STEP = { SoundSheets::SANDY_STEP };
inline const std::vector<std::string> STONE_STEP = { SoundSheets::STONE_STEP };
inline const std::vector<std::string> WOODY_STEP = { SoundSheets::WOODY_STEP };

// Inventory selection.
inline const std::vector<std::string> TOOL_SWAP = { SoundSheets::TOOL_SWAP };
inline const std::vector<std::string> SMALL_SELECT = {
	SoundSheets::SMALL_SELECT
};

// Config in-game
inline const std::vector<std::string> BIG_SELECT = { SoundSheets::BIG_SELECT };
inline const std::vector<std::string> BIG_DESELECT = {
	SoundSheets::BIG_DESELECT,
};
} // namespace SoundEvents

#endif //STARDEW_VALLEY_SOUND_CONSTANTS_H
