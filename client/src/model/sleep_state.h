#ifndef __SLEEP_STATE_H__
#define __SLEEP_STATE_H__

#include <cstdint>

// NEW_DAY: the day changed, until the player presses OK.
enum class SleepPhase { AWAKE, WAITING, NEW_DAY };

// The screens between two days: waiting for the other players to sleep, and
// the one of the new day.
class SleepState {
    private:
	SleepPhase phase;
	uint32_t new_day;

	SleepState(const SleepState &) = delete;
	SleepState &operator=(const SleepState &) = delete;

    public:
	SleepState();

	SleepPhase get_phase() const;
	uint32_t get_new_day() const;

	void wait_for_others();
	void start_day(uint32_t day);
	void wake_up();

	~SleepState() = default;
};

#endif // __SLEEP_STATE_H__
