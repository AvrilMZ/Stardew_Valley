#include "constant_rate_loop.h"

#include <stdexcept>
#include <thread>

static std::chrono::steady_clock::duration duration_for(uint32_t fps)
{
	if (fps == 0)
		throw std::invalid_argument(
			"target_fps must be greater than 0");
	return std::chrono::duration_cast<std::chrono::steady_clock::duration>(
		       std::chrono::seconds(1)) /
	       fps;
}

ConstantRateLoop::ConstantRateLoop(uint32_t target_fps)
	: frame_duration(duration_for(target_fps))
	, next_frame(Clock::now() + frame_duration)
{
}

uint64_t ConstantRateLoop::sleep_until_next_frame()
{
	Clock::time_point now = Clock::now();

	// On time
	if (now < next_frame) {
		std::this_thread::sleep_until(next_frame);
		next_frame += frame_duration;
		return 1;
	}

	// Late
	uint64_t elapsed_frames = (now - next_frame) / frame_duration + 1;
	next_frame += elapsed_frames * frame_duration;
	return elapsed_frames;
}
