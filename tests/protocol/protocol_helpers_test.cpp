#include "common/protocol/protocol_helpers.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "common/customization/character.h"
#include "tests/protocol/support/socket_test.h"
#include "tests/protocol/support/test_appearance.h"

namespace Helpers = Protocol::Helpers;

namespace
{
class ProtocolHelpersTest : public tests::SocketTest {};
} // namespace

// ------------------------------------------------- Armado del buffer

// Comprueba que un uint16 se agregue en big endian.
TEST_F(ProtocolHelpersTest, AddsUint16InBigEndian)
{
	std::vector<uint8_t> buffer;

	Helpers::add_uint16_to_buffer(buffer, 0xABCD);

	const std::vector<uint8_t> expected = { 0xAB, 0xCD };
	EXPECT_EQ(buffer, expected);
}

// Comprueba que un uint32 se agregue en big endian.
TEST_F(ProtocolHelpersTest, AddsUint32InBigEndian)
{
	std::vector<uint8_t> buffer;

	Helpers::add_uint32_to_buffer(buffer, 0x0A1B2C3D);

	const std::vector<uint8_t> expected = { 0x0A, 0x1B, 0x2C, 0x3D };
	EXPECT_EQ(buffer, expected);
}

// Comprueba que un string se agregue con su largo (uint32) adelante.
TEST_F(ProtocolHelpersTest, AddsStringWithItsSize)
{
	std::vector<uint8_t> buffer;

	Helpers::add_string_with_sz_to_buffer(buffer, "hola");

	const std::vector<uint8_t> expected = { 0x00, 0x00, 0x00, 0x04,
						'h',  'o',  'l',  'a' };
	EXPECT_EQ(buffer, expected);
}

// Comprueba que un string vacío se agregue solo con largo 0.
TEST_F(ProtocolHelpersTest, AddsEmptyStringAsZeroSize)
{
	std::vector<uint8_t> buffer;

	Helpers::add_string_with_sz_to_buffer(buffer, "");

	const std::vector<uint8_t> expected = { 0x00, 0x00, 0x00, 0x00 };
	EXPECT_EQ(buffer, expected);
}

// Comprueba que la apariencia se agregue en el orden del protocolo:
// pelo, remera, pantalón, accesorio, sombrero y color (r, g, b).
TEST_F(ProtocolHelpersTest, AddsAppearanceInProtocolOrder)
{
	std::vector<uint8_t> buffer;
	const Customization::Character character =
		tests::make_customized_character("Mel");

	Helpers::add_appearance_to_buffer(buffer, character.appearance);

	const std::vector<uint8_t> expected = {
		static_cast<uint8_t>(Customization::Hair::HAIR_2),
		static_cast<uint8_t>(Customization::Shirt::SHIRT_2),
		static_cast<uint8_t>(Customization::Pants::PANTS_3),
		static_cast<uint8_t>(Customization::Accessory::ACCESSORY_1),
		static_cast<uint8_t>(Customization::Hat::NONE),
		10,
		20,
		30,
	};
	EXPECT_EQ(buffer, expected);
}

// ------------------------------------------------ Envío y recepción

// Comprueba que un uint8 llegue igual.
TEST_F(ProtocolHelpersTest, SendsAndReceivesUint8)
{
	Helpers::send_uint8(client, 0x11);

	EXPECT_EQ(Helpers::recv_uint8(server), 0x11);
}

// Comprueba que un uint16 llegue igual.
TEST_F(ProtocolHelpersTest, SendsAndReceivesUint16)
{
	Helpers::send_uint16(client, 0x1234);

	EXPECT_EQ(Helpers::recv_uint16(server), 0x1234);
}

// Comprueba que un uint32 llegue igual.
TEST_F(ProtocolHelpersTest, SendsAndReceivesUint32)
{
	Helpers::send_uint32(client, 0xA1B2C3D4);

	EXPECT_EQ(Helpers::recv_uint32(server), 0xA1B2C3D4);
}

// Comprueba que un string llegue igual.
TEST_F(ProtocolHelpersTest, SendsAndReceivesString)
{
	Helpers::send_str_with_len(client, "hola quiero promocionar");

	EXPECT_EQ(Helpers::recv_str_with_len(server),
		  "hola quiero promocionar");
}

// Comprueba que un buffer llegue byte por byte en el mismo orden.
TEST_F(ProtocolHelpersTest, SendsBufferInOrder)
{
	const std::vector<uint8_t> buffer = { 0x01, 0x02, 0x03 };

	Helpers::send_buffer(client, buffer);

	EXPECT_EQ(Helpers::recv_uint8(server), 0x01);
	EXPECT_EQ(Helpers::recv_uint8(server), 0x02);
	EXPECT_EQ(Helpers::recv_uint8(server), 0x03);
}

// Comprueba que un personaje armado con add_character_to_buffer se lea igual
// con recv_character.
TEST_F(ProtocolHelpersTest, SendsAndReceivesCharacter)
{
	const Customization::Character character =
		tests::make_customized_character("pepe");
	std::vector<uint8_t> buffer;

	Helpers::add_character_to_buffer(buffer, character);
	Helpers::send_buffer(client, buffer);

	tests::expect_same_character(Helpers::recv_character(server),
				     character);
}
