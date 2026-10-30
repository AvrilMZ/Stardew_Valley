#ifndef __CONSTANT_RATE_LOOP_H__
#define __CONSTANT_RATE_LOOP_H__

#include <chrono>
#include <cstdint>

// Keeps a loop running at a fixed rate (target_fps iterations per second).
class ConstantRateLoop {
    private:
	using Clock = std::chrono::steady_clock;

	const Clock::duration frame_duration;
	Clock::time_point next_frame;

    public:
	explicit ConstantRateLoop(uint32_t target_fps);

	// Sleeps whatever is left of the current frame. If the iteration took
	// longer than a frame, it does not sleep and skips the lost frames.
	// Returns how many frames passed since the previous call (1 if on time).
	uint64_t sleep_until_next_frame();

	[[nodiscard]] Clock::duration get_frame_duration() const noexcept
	{
		return frame_duration;
	};
};

#endif // __CONSTANT_RATE_LOOP_H__
