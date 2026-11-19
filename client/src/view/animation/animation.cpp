#include "animation.h"

#include <algorithm>
#include <utility>

#include "common/config.h"

Animation::Animation(std::vector<int> sequence, uint32_t ms_per_frame,
		     uint32_t game_fps, bool loops)
	: frames(std::move(sequence))
	, step_ms(ms_per_frame)
	, fps(game_fps)
	, loops(loops)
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

uint64_t Animation::current_step() const
{
	uint64_t elapsed_ms = ticks * MS_PER_SECOND / fps;
	return elapsed_ms / step_ms;
}

int Animation::current_frame() const
{
	uint64_t step = current_step();
	if (loops)
		return frames[step % frames.size()];
	return frames[std::min<uint64_t>(step, frames.size() - 1)];
}

bool Animation::finished() const
{
	return !loops && current_step() >= frames.size();
}
