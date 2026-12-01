#include "sleep_controller.h"

SleepController::SleepController(const SleepState &sleep)
	: sleep(sleep)
	, TAKEN_EVENTS({ SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
			 SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP,
			 SDL_MOUSEWHEEL })
{
}

bool SleepController::handle_event(const SDL_Event &event)
{
	return sleep.get_phase() != SleepPhase::AWAKE &&
	       TAKEN_EVENTS.count(event.type) > 0;
}
