#ifndef __SLEEP_CONTROLLER_H__
#define __SLEEP_CONTROLLER_H__

#include <set>

#include <SDL2/SDL.h>

#include "client/src/model/sleep_state.h"

// While the player is asleep or the new day is shown, nothing else can be
// done: every key and click is taken.
class SleepController {
    private:
	const SleepState &sleep;
	// Every input the screens take: keys, clicks and the mouse wheel.
	const std::set<Uint32> TAKEN_EVENTS;

	SleepController(const SleepController &) = delete;
	SleepController &operator=(const SleepController &) = delete;

    public:
	explicit SleepController(const SleepState &sleep);

	// While not awake, takes every input. False if awake.
	bool handle_event(const SDL_Event &event);

	~SleepController() = default;
};

#endif // __SLEEP_CONTROLLER_H__
