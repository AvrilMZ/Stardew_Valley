#ifndef ENEMY_DTO_H
#define ENEMY_DTO_H

#include <cstdint>
#include <vector>

#include "common/socket.h"
#include "common/direction.h"
#include "common/enemy_kind.h"
#include "common/flame_type.h"
#include "common/math/coordinate.h"
#include "common/protocol/protocol_helpers.h"

namespace Protocol::Server::Message::DTO
{

struct EnemyState {
	uint32_t id;
	math::Coordinate coordinate;
	common::Direction direction;
	uint32_t health;
	uint32_t max_health;
	EnemyKind kind;
	FlameType flame;
	bool alive;
	bool moving;
	bool hurt; // true mientras dura la animación de recibir daño
	bool attacking; // true mientras dura la animación de atacar al jugador
	bool reviving; // true mientras hay sangre donde los vampiros reviven
	math::Coordinate blood_tile; // tile donde cayó esa sangre

	void serialize(std::vector<uint8_t> &buffer) const
	{
		uint32_t x = static_cast<uint32_t>(coordinate.x);
		uint32_t y = static_cast<uint32_t>(coordinate.y);
		Protocol::Helpers::add_uint32_to_buffer(buffer, id);
		Protocol::Helpers::add_uint32_to_buffer(buffer, x);
		Protocol::Helpers::add_uint32_to_buffer(buffer, y);
		buffer.push_back(static_cast<uint8_t>(direction));
		Protocol::Helpers::add_uint32_to_buffer(buffer, health);
		Protocol::Helpers::add_uint32_to_buffer(buffer, max_health);
		buffer.push_back(static_cast<uint8_t>(kind));
		buffer.push_back(static_cast<uint8_t>(flame));
		buffer.push_back(static_cast<uint8_t>(alive));
		buffer.push_back(static_cast<uint8_t>(moving));
		buffer.push_back(static_cast<uint8_t>(hurt));
		buffer.push_back(static_cast<uint8_t>(attacking));
		buffer.push_back(static_cast<uint8_t>(reviving));
		Protocol::Helpers::add_uint32_to_buffer(
			buffer, static_cast<uint32_t>(blood_tile.x));
		Protocol::Helpers::add_uint32_to_buffer(
			buffer, static_cast<uint32_t>(blood_tile.y));
	}

	static EnemyState deserialize(Socket &skt)
	{
		uint32_t id = Protocol::Helpers::recv_uint32(skt);
		uint32_t x = Protocol::Helpers::recv_uint32(skt);
		uint32_t y = Protocol::Helpers::recv_uint32(skt);
		uint8_t direction = Protocol::Helpers::recv_uint8(skt);
		uint32_t health = Protocol::Helpers::recv_uint32(skt);
		uint32_t max_health = Protocol::Helpers::recv_uint32(skt);
		uint8_t kind = Protocol::Helpers::recv_uint8(skt);
		uint8_t flame = Protocol::Helpers::recv_uint8(skt);
		uint8_t alive = Protocol::Helpers::recv_uint8(skt);
		uint8_t moving = Protocol::Helpers::recv_uint8(skt);
		uint8_t hurt = Protocol::Helpers::recv_uint8(skt);
		uint8_t attacking = Protocol::Helpers::recv_uint8(skt);
		uint8_t reviving = Protocol::Helpers::recv_uint8(skt);
		uint32_t blood_x = Protocol::Helpers::recv_uint32(skt);
		uint32_t blood_y = Protocol::Helpers::recv_uint32(skt);
		return EnemyState{ id,
				   math::Coordinate(x, y),
				   static_cast<common::Direction>(direction),
				   health,
				   max_health,
				   static_cast<EnemyKind>(kind),
				   static_cast<FlameType>(flame),
				   static_cast<bool>(alive),
				   static_cast<bool>(moving),
				   static_cast<bool>(hurt),
				   static_cast<bool>(attacking),
				   static_cast<bool>(reviving),
				   math::Coordinate(blood_x, blood_y) };
	}

	bool operator==(const EnemyState &) const = default;
};

} // namespace Protocol::Server::Message::DTO

#endif // ENEMY_DTO_H
