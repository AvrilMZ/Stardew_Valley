#ifndef CUSTOMIZATION_CHARACTER_H
#define CUSTOMIZATION_CHARACTER_H

#include <string>

#include "appearance.h"
#include "common/protocol/protocol_helpers.h"

namespace Customization
{

struct Character {
	std::string name;
	Appearance appearance;
};

}

#endif // CUSTOMIZATION_CHARACTER_H
