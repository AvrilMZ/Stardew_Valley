#ifndef __ANIMATION_H__
#define __ANIMATION_H__

#include <cstdint>
#include <vector>

#include "common/config.h"

// Sequence of sprite-sheet columns played over time.
class Animation {
    private:
	std::vector<int> frames;
	uint64_t step_ms;
	uint64_t fps = FPS;
	uint64_t ticks = 0;

    public:
	Animation(std::vector<int> sequence, uint32_t ms_per_frame,
		  uint32_t loop_fps);

	void update(uint64_t it);

	void reset();

	int current_frame() const;
};

#endif // __ANIMATION_H__
