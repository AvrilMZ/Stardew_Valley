//
// Created by avrilmz on 11/21/26.
//

#include "care_all_animals.h"

namespace application::command
{
CareAllAnimalsCommand::CareAllAnimalsCommand(animal::AnimalService &animals)
	: animals_(animals)
{
}

void CareAllAnimalsCommand::execute()
{
	animals_.care_all();
}
} // namespace application::command
