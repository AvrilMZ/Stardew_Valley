#include "animation.h"

#include <stdexcept>
#include <utility>

#include "common/config.h"

Animation::Animation(std::vector<int> sequence, uint32_t ms_per_frame,
		     uint32_t loop_fps)
	: frames(std::move(sequence))
	, step_ms(ms_per_frame)
	, fps(loop_fps)
{
}

void Animation::update(uint64_t it)
{
	ticks += it;
}

void Animation::reset()
{
	ticks = 0;
}

int Animation::current_frame() const
{
	uint64_t elapsed_ms = ticks * MS_PER_SECOND / fps;
	return frames[(elapsed_ms / step_ms) % frames.size()];
}
