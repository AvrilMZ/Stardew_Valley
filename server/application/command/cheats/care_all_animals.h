//
// Created by avrilmz on 11/21/26.
//

#ifndef STARDEW_VALLEY_CARE_ALL_ANIMALS_H
#define STARDEW_VALLEY_CARE_ALL_ANIMALS_H
#include "i_cheat_command.h"
#include "server/application/animal/animal_service.h"

namespace application::command
{
class CareAllAnimalsCommand final : public ICheatCommand {
    public:
	explicit CareAllAnimalsCommand(animal::AnimalService &animals);

	void execute() override;
	[[nodiscard]] std::string_view name() const noexcept override
	{
		return "care_all_animals";
	}

	CareAllAnimalsCommand(const CareAllAnimalsCommand &) = delete;
	CareAllAnimalsCommand &
	operator=(const CareAllAnimalsCommand &) = delete;

    private:
	animal::AnimalService &animals_;
};
} // namespace application::command

#endif //STARDEW_VALLEY_CARE_ALL_ANIMALS_H
