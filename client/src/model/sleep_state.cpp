#include "sleep_state.h"

SleepState::SleepState()
	: phase(SleepPhase::AWAKE)
	, new_day(0)
{
}

SleepPhase SleepState::get_phase() const
{
	return phase;
}

uint32_t SleepState::get_new_day() const
{
	return new_day;
}

void SleepState::wait_for_others()
{
	phase = SleepPhase::WAITING;
}

void SleepState::start_day(uint32_t day)
{
	new_day = day;
	phase = SleepPhase::NEW_DAY;
}

void SleepState::wake_up()
{
	phase = SleepPhase::AWAKE;
}
