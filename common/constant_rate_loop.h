#ifndef __CONSTANT_RATE_LOOP_H__
#define __CONSTANT_RATE_LOOP_H__

#include <chrono>

class ConstantRateLoop {
public:
	explicit ConstantRateLoop(uint32_t target_fps);
	~ConstantRateLoop() = default;

	/**
	 * @brief Waits if necessary to maintain the target frame rate and calculates the number of iterations to process.
	 *
	 * @return The number of iterations to execute.
	 */
	uint64_t sleep_and_calc_next_it();

private:
	ConstantRateLoop(const ConstantRateLoop &) = delete;
	ConstantRateLoop &operator=(const ConstantRateLoop &) = delete;

	uint32_t frame_duration_ms;
	uint64_t previous_frame_ms;

	/**
	 * @brief Returns the current time in milliseconds.
	 *
	 * @return The current time in milliseconds since the steady clock's epoch.
	 */
	uint64_t get_current_time() const;
};

#endif // __CONSTANT_RATE_LOOP_H__
