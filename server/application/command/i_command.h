//
// Created by avril on 25/9/26.
//

#ifndef STARDEW_VALLEY_ICOMMAND_H
#define STARDEW_VALLEY_ICOMMAND_H

namespace application::command
{
class ICommand {
public:
	ICommand() = default;
	virtual ~ICommand() = default;

	/**
	 * @brief Executes the command.
	 */
	virtual void execute() = 0;

	ICommand(const ICommand &) = delete;
	ICommand &operator=(const ICommand &) = delete;
};
} // namespace application::command

#endif //STARDEW_VALLEY_ICOMMAND_H
