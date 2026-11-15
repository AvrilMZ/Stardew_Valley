#ifndef PROTOCOL_HELPERS_H
#define PROTOCOL_HELPERS_H

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/socket.h"
#include "common/customization/appearance.h"
#include "common/customization/character.h"

namespace Protocol
{

struct ConnectionClosed : public std::runtime_error {
	ConnectionClosed()
		: std::runtime_error("Connection closed")
	{
	}
};

namespace Helpers
{

void sendall_or_throw(Socket &skt, const void *data, unsigned int sz);
void recvall_or_throw(Socket &skt, void *data, unsigned int sz);

void send_buffer(Socket &skt, const std::vector<uint8_t> &buffer);
void send_uint8(Socket &skt, uint8_t n);
void send_uint16(Socket &skt, uint16_t n);
void send_uint32(Socket &skt, uint32_t n);
void send_str_with_len(Socket &skt, const std::string &str);

uint8_t recv_uint8(Socket &skt);
uint16_t recv_uint16(Socket &skt);
uint32_t recv_uint32(Socket &skt);
std::string recv_str_with_len(Socket &skt);
Customization::Appearance recv_appearance(Socket &skt);
Customization::Character recv_character(Socket &skt);

void add_uint16_to_buffer(std::vector<uint8_t> &buffer, uint16_t value);
void add_uint32_to_buffer(std::vector<uint8_t> &buffer, uint32_t value);
void add_string_with_sz_to_buffer(std::vector<uint8_t> &buffer,
				  const std::string &str);
void add_buffer_to_buffer(const std::vector<uint8_t> &src,
			  std::vector<uint8_t> &dst);
void add_appearance_to_buffer(std::vector<uint8_t> &buffer,
			      const Customization::Appearance &appearance);
void add_character_to_buffer(std::vector<uint8_t> &buffer,
			     const Customization::Character &character);

} // namespace Helpers

} // namespace Protocol

#endif // PROTOCOL_HELPERS_H
