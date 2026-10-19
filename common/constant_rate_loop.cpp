#include "constant_rate_loop.h"

#include <thread>

#define MS_PER_SECOND 1000

ConstantRateLoop::ConstantRateLoop(const uint32_t target_fps)
	: frame_duration_ms(MS_PER_SECOND / target_fps)
	, previous_frame_ms(get_current_time())
{
}

uint64_t ConstantRateLoop::get_current_time() const
{
	const auto now = std::chrono::steady_clock::now().time_since_epoch();
	return std::chrono::duration_cast<std::chrono::milliseconds>(now)
		.count();
}

uint64_t ConstantRateLoop::sleep_and_calc_next_it()
{
	const uint64_t current_time = get_current_time();
	const uint64_t elapsed_ms = current_time - previous_frame_ms;

	// If current frame amount is lees than target fps, sleep
	if (elapsed_ms < frame_duration_ms) {
		const uint64_t remaining_ms = frame_duration_ms - elapsed_ms;
		std::this_thread::sleep_for(
			std::chrono::milliseconds(remaining_ms));
		previous_frame_ms = current_time + remaining_ms;
		return 1;
	}

	uint64_t elapsed_iterations = elapsed_ms / frame_duration_ms;
	if (elapsed_iterations == 0) {
		elapsed_iterations = 1;
	}

	previous_frame_ms = current_time;
	return elapsed_iterations;
}
