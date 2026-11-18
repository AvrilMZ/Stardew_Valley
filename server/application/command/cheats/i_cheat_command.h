//
// Created by avrilmz on 11/17/26.
//

#ifndef STARDEW_VALLEY_I_CHEAT_COMMAND_H
#define STARDEW_VALLEY_I_CHEAT_COMMAND_H

#include "server/application/command/i_command.h"

#include <string_view>

namespace application::command
{
class ICheatCommand : public ICommand {
    public:
	~ICheatCommand() override = default;

	/**
	 * @brief Nombre descriptivo del cheat.
	 */
	[[nodiscard]] virtual std::string_view name() const noexcept = 0;
};
} // namespace application::command

#endif //STARDEW_VALLEY_I_CHEAT_COMMAND_H