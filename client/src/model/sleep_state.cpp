#include "sleep_state.h"

#include <algorithm>

SleepState::SleepState()
	: phase(SleepPhase::AWAKE)
	, day_start()
	, NEW_DAY_DURATION(std::chrono::milliseconds(800))
{
}

SleepPhase SleepState::get_phase() const
{
	if (phase == SleepPhase::NEW_DAY && new_day_progress() >= 1.0) {
		return SleepPhase::AWAKE;
	}
	return phase;
}

double SleepState::new_day_progress() const
{
	std::chrono::duration<double> elapsed = Clock::now() - day_start;
	std::chrono::duration<double> total = NEW_DAY_DURATION;
	return std::min(elapsed / total, 1.0);
}

void SleepState::wait_for_others()
{
	phase = SleepPhase::WAITING;
}

void SleepState::start_day()
{
	day_start = Clock::now();
	phase = SleepPhase::NEW_DAY;
}
