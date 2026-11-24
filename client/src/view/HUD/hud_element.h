#ifndef __HUD_ELEMENT_H__
#define __HUD_ELEMENT_H__

#include <SDL2pp/SDL2pp.hh>

#include "client/src/model/world_state.h"

// Something of the HUD. Is updated with the state and the size of the screen
// once per frame.
class HudElement {
    public:
	// Reads what it needs from the state and places itself.
	virtual void update(const WorldState &state,
			    const SDL2pp::Point &screen) = 0;
	// Draws what update prepared.
	virtual void draw() = 0;

	virtual ~HudElement() = default;
};

#endif // __HUD_ELEMENT_H__
