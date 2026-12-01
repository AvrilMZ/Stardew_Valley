#ifndef STARDEW_VALLEY_TEST_APPEARANCE_H
#define STARDEW_VALLEY_TEST_APPEARANCE_H

#include <gtest/gtest.h>

#include <string>

#include "common/customization/character.h"

namespace tests
{

/**
 * @brief Personaje con todos los campos de la apariencia
 * distintos entre sí y distintos del valor por defecto.
 */
inline Customization::Character
make_customized_character(const std::string &name)
{
	Customization::Appearance appearance{};
	appearance.hair = Customization::Hair::HAIR_2;
	appearance.shirt = Customization::Shirt::SHIRT_2;
	appearance.pants = Customization::Pants::PANTS_3;
	appearance.accessory = Customization::Accessory::ACCESSORY_1;
	appearance.hat = Customization::Hat::NONE;
	appearance.hair_color = Customization::Color{ 10, 20, 30 };
	return Customization::Character{ name, appearance };
}

inline void expect_same_character(const Customization::Character &received,
				  const Customization::Character &sent)
{
	EXPECT_EQ(received.name, sent.name);
	EXPECT_EQ(received.appearance.hair, sent.appearance.hair);
	EXPECT_EQ(received.appearance.shirt, sent.appearance.shirt);
	EXPECT_EQ(received.appearance.pants, sent.appearance.pants);
	EXPECT_EQ(received.appearance.accessory, sent.appearance.accessory);
	EXPECT_EQ(received.appearance.hat, sent.appearance.hat);
	EXPECT_EQ(received.appearance.hair_color.r,
		  sent.appearance.hair_color.r);
	EXPECT_EQ(received.appearance.hair_color.g,
		  sent.appearance.hair_color.g);
	EXPECT_EQ(received.appearance.hair_color.b,
		  sent.appearance.hair_color.b);
}

} // namespace tests

#endif // STARDEW_VALLEY_TEST_APPEARANCE_H
