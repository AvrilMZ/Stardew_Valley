#ifndef STARDEW_VALLEY_TEST_CHARACTER_H
#define STARDEW_VALLEY_TEST_CHARACTER_H

#include <string>

#include "common/customization/character.h"

namespace tests
{
inline Customization::Character make_character(const std::string &name)
{
	return Customization::Character{ name, Customization::Appearance{} };
}
} // namespace tests

#endif // STARDEW_VALLEY_TEST_CHARACTER_H
