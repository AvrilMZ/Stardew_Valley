//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_ADVANCE_DAY_H
#define STARDEW_VALLEY_ADVANCE_DAY_H

#include "i_cheat_command.h"
#include "server/application/day/day_service.h"

namespace application::command
{
class AdvanceDayCommand final : public ICheatCommand {
    public:
	explicit AdvanceDayCommand(day::DayService &day);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "advance_day";
	}

	AdvanceDayCommand(const AdvanceDayCommand &) = delete;
	AdvanceDayCommand &operator=(const AdvanceDayCommand &) = delete;

    private:
	day::DayService &day_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_ADVANCE_DAY_H