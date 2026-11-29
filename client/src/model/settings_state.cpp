#include "settings_state.h"

#include <algorithm>

namespace
{
constexpr int MIN_PERCENT = 0;
constexpr int MAX_PERCENT = 100;
} // namespace

SettingsState::SettingsState()
	: opened(false)
	, music_percent(MAX_PERCENT)
	, effects_percent(MAX_PERCENT)
{
}

bool SettingsState::is_open() const
{
	return opened;
}

void SettingsState::open()
{
	opened = true;
}

void SettingsState::close()
{
	opened = false;
}

int SettingsState::music() const
{
	return music_percent;
}

int SettingsState::effects() const
{
	return effects_percent;
}

// Delta is negative to lower it; clamp keeps it between 0 and 100.
void SettingsState::change_music(int delta)
{
	music_percent =
		std::clamp(music_percent + delta, MIN_PERCENT, MAX_PERCENT);
}

// Same as change_music, for the sound effects.
void SettingsState::change_effects(int delta)
{
	effects_percent =
		std::clamp(effects_percent + delta, MIN_PERCENT, MAX_PERCENT);
}
