#include "advance_day.h"

namespace application::command
{
AdvanceDayCommand::AdvanceDayCommand(day::DayService &day)
	: day_(day)
{
}

void AdvanceDayCommand::execute()
{
	day_.skip_to_next_day();
}
} // namespace application::command