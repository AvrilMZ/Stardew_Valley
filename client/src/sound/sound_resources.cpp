#include "sound_resources.h"

#include "sound_constants.h"

// MIX_MAX_VOLUME: Volume of a chunk
constexpr int STEP_VOLUME = MIX_MAX_VOLUME / 2;
constexpr int FIREBALL_VOLUME = MIX_MAX_VOLUME / 4;
constexpr int ANIMAL_VOLUME = MIX_MAX_VOLUME / 4;

std::vector<std::string> SoundResources::character_sheets() const
{
	return { SoundSheets::CHICKEN_BAWK_1, SoundSheets::CHICKEN_BAWK_2,
		 SoundSheets::CHICKEN_CLUCK,  SoundSheets::COW_MOO_1,
		 SoundSheets::COW_MOO_2,      SoundSheets::COW_MOO_3,
		 SoundSheets::MONSTER_DEAD,   SoundSheets::SKELETON_DIE,
		 SoundSheets::SKELETON_HIT,   SoundSheets::SKELETON_STEP };
}

std::vector<std::string> SoundResources::action_sheets() const
{
	return { SoundSheets::FIREBALL,	      SoundSheets::BIG_DESELECT,
		 SoundSheets::BIG_SELECT,     SoundSheets::COIN,
		 SoundSheets::DEATH,	      SoundSheets::DIALOGUE_CHARACTER,
		 SoundSheets::GIVE_GIFT,      SoundSheets::GLUG,
		 SoundSheets::GRASSY_STEP,    SoundSheets::HAMMER,
		 SoundSheets::HARVEST,	      SoundSheets::HEAL,
		 SoundSheets::HIT_ENEMY,      SoundSheets::HOE_HIT,
		 SoundSheets::OPEN_CHEST,     SoundSheets::PURCHASE_CLICK,
		 SoundSheets::QUEST_COMPLETE, SoundSheets::SANDY_STEP,
		 SoundSheets::SELL,	      SoundSheets::STARDROP,
		 SoundSheets::STONE_STEP,     SoundSheets::TOOL_SWAP,
		 SoundSheets::WOODY_STEP };
}

std::vector<std::string> SoundResources::ambience_sheets() const
{
	return { SoundSheets::DARK_CAVE, SoundSheets::SPRING_DAY };
}

void SoundResources::init(SoundManager &sounds) const
{
	for (const std::string &sheet : character_sheets()) {
		sounds.load(sheet);
	}
	for (const std::string &sheet : action_sheets()) {
		sounds.load(sheet);
	}

	const std::vector<std::string> steps = {
		SoundSheets::SANDY_STEP,
		SoundSheets::STONE_STEP,
		SoundSheets::WOODY_STEP,
		SoundSheets::GRASSY_STEP,
	};
	for (const std::string &step : steps) {
		sounds.set_volume(step, STEP_VOLUME);
	}
	sounds.set_volume(SoundSheets::FIREBALL, FIREBALL_VOLUME);

	const std::vector<std::string> chickens = {
		SoundSheets::CHICKEN_BAWK_1,
		SoundSheets::CHICKEN_BAWK_2,
		SoundSheets::CHICKEN_CLUCK,
	};
	for (const std::string &chicken : chickens) {
		sounds.set_volume(chicken, ANIMAL_VOLUME);
	}

	const std::vector<std::string> cows = { SoundSheets::COW_MOO_1,
						SoundSheets::COW_MOO_2,
						SoundSheets::COW_MOO_3 };
	for (const std::string &cow : cows) {
		sounds.set_volume(cow, ANIMAL_VOLUME / 2);
	}

	for (const std::string &sheet : ambience_sheets()) {
		sounds.load_music(sheet);
	}
}
