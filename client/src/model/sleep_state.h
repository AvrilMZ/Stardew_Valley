#ifndef __SLEEP_STATE_H__
#define __SLEEP_STATE_H__

#include <chrono>

enum class SleepPhase { AWAKE, WAITING, NEW_DAY };

class SleepState {
    private:
	using Clock = std::chrono::steady_clock;

	SleepPhase phase;
	Clock::time_point day_start;
	const Clock::duration NEW_DAY_DURATION;

	SleepState(const SleepState &) = delete;
	SleepState &operator=(const SleepState &) = delete;

    public:
	SleepState();

	SleepPhase get_phase() const;
	double new_day_progress() const;

	void wait_for_others();
	void start_day();

	~SleepState() = default;
};

#endif // __SLEEP_STATE_H__
