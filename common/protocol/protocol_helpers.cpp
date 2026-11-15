#include "protocol_helpers.h"

#include <cstdint>
#include <string>
#include <vector>

#include <netinet/in.h>

#include "common/socket.h"
#include "common/customization/accessory.h"
#include "common/customization/character.h"
#include "common/customization/color.h"
#include "common/customization/hair.h"
#include "common/customization/hat.h"
#include "common/customization/pants.h"
#include "common/customization/shirt.h"

void Protocol::Helpers::sendall_or_throw(Socket &skt, const void *data,
					 unsigned int sz)
{
	if (skt.sendall(data, sz) != static_cast<int>(sz)) {
		throw ConnectionClosed();
	}
}

void Protocol::Helpers::recvall_or_throw(Socket &skt, void *data,
					 unsigned int sz)
{
	if (skt.recvall(data, sz) != static_cast<int>(sz)) {
		throw ConnectionClosed();
	}
}

void Protocol::Helpers::send_buffer(Socket &skt,
				    const std::vector<uint8_t> &buffer)
{
	Protocol::Helpers::sendall_or_throw(skt, buffer.data(), buffer.size());
}

void Protocol::Helpers::send_uint8(Socket &skt, uint8_t n)
{
	Protocol::Helpers::sendall_or_throw(skt, &n, sizeof(n));
}

void Protocol::Helpers::send_uint16(Socket &skt, uint16_t n)
{
	n = htons(n);
	Protocol::Helpers::sendall_or_throw(skt, &n, sizeof(n));
}

void Protocol::Helpers::send_uint32(Socket &skt, uint32_t n)
{
	n = htonl(n);
	Protocol::Helpers::sendall_or_throw(skt, &n, sizeof(n));
}

void Protocol::Helpers::send_str_with_len(Socket &skt, const std::string &str)
{
	Protocol::Helpers::send_uint32(skt, str.size());
	Protocol::Helpers::sendall_or_throw(skt, str.data(), str.size());
}

uint8_t Protocol::Helpers::recv_uint8(Socket &skt)
{
	uint8_t n;
	Protocol::Helpers::recvall_or_throw(skt, &n, sizeof(n));
	return n;
}

uint16_t Protocol::Helpers::recv_uint16(Socket &skt)
{
	uint16_t n;
	Protocol::Helpers::recvall_or_throw(skt, &n, sizeof(n));
	n = ntohs(n);
	return n;
}

uint32_t Protocol::Helpers::recv_uint32(Socket &skt)
{
	uint32_t n;
	Protocol::Helpers::recvall_or_throw(skt, &n, sizeof(n));
	n = ntohl(n);
	return n;
}

std::string Protocol::Helpers::recv_str_with_len(Socket &skt)
{
	uint32_t len_str = Protocol::Helpers::recv_uint32(skt);
	std::vector<char> str_buf(len_str);
	Protocol::Helpers::recvall_or_throw(skt, str_buf.data(), len_str);
	std::string str(str_buf.begin(), str_buf.end());
	return str;
}

Customization::Appearance Protocol::Helpers::recv_appearance(Socket &skt)
{
	uint8_t hair = Protocol::Helpers::recv_uint8(skt);
	uint8_t shirt = Protocol::Helpers::recv_uint8(skt);
	uint8_t pants = Protocol::Helpers::recv_uint8(skt);
	uint8_t hat = Protocol::Helpers::recv_uint8(skt);
	uint8_t accessory = Protocol::Helpers::recv_uint8(skt);
	uint8_t r = Protocol::Helpers::recv_uint8(skt);
	uint8_t g = Protocol::Helpers::recv_uint8(skt);
	uint8_t b = Protocol::Helpers::recv_uint8(skt);
	return Customization::Appearance{
		static_cast<Customization::Hair>(hair),
		static_cast<Customization::Shirt>(shirt),
		static_cast<Customization::Pants>(pants),
		static_cast<Customization::Accessory>(accessory),
		static_cast<Customization::Hat>(hat),
		Customization::Color{ r, g, b },
	};
}

Customization::Character Protocol::Helpers::recv_character(Socket &skt)
{
	std::string name = recv_str_with_len(skt);
	Customization::Appearance appearance = recv_appearance(skt);
	return Customization::Character{ name, appearance };
}

void Protocol::Helpers::add_uint16_to_buffer(std::vector<uint8_t> &buffer,
					     uint16_t value)
{
	uint16_t net_value = htons(value);
	const uint8_t *p = reinterpret_cast<const uint8_t *>(&net_value);
	buffer.insert(buffer.end(), p, p + sizeof(uint16_t));
}

void Protocol::Helpers::add_uint32_to_buffer(std::vector<uint8_t> &buffer,
					     uint32_t value)
{
	uint32_t net_value = htonl(value);
	const uint8_t *p = reinterpret_cast<const uint8_t *>(&net_value);
	buffer.insert(buffer.end(), p, p + sizeof(uint32_t));
}

void Protocol::Helpers::add_string_with_sz_to_buffer(
	std::vector<uint8_t> &buffer, const std::string &str)
{
	Protocol::Helpers::add_uint32_to_buffer(buffer, str.size());
	buffer.insert(buffer.end(), str.begin(), str.end());
}

void Protocol::Helpers::add_buffer_to_buffer(const std::vector<uint8_t> &src,
					     std::vector<uint8_t> &dst)
{
	dst.insert(dst.end(), src.begin(), src.end());
}

void Protocol::Helpers::add_appearance_to_buffer(
	std::vector<uint8_t> &buffer,
	const Customization::Appearance &appearance)
{
	buffer.push_back(static_cast<uint8_t>(appearance.hair));
	buffer.push_back(static_cast<uint8_t>(appearance.shirt));
	buffer.push_back(static_cast<uint8_t>(appearance.pants));
	buffer.push_back(static_cast<uint8_t>(appearance.accessory));
	buffer.push_back(static_cast<uint8_t>(appearance.hat));
	buffer.push_back(static_cast<uint8_t>(appearance.hair_color.r));
	buffer.push_back(static_cast<uint8_t>(appearance.hair_color.g));
	buffer.push_back(static_cast<uint8_t>(appearance.hair_color.b));
}

void Protocol::Helpers::add_character_to_buffer(
	std::vector<uint8_t> &buffer, const Customization::Character &character)
{
	Protocol::Helpers::add_string_with_sz_to_buffer(buffer, character.name);
	Protocol::Helpers::add_appearance_to_buffer(buffer,
						    character.appearance);
}
