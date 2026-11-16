#ifndef ENEMY_KIND_H
#define ENEMY_KIND_H

#include <cstdint>

enum class EnemyKind : std::uint8_t {
	Skeleton,
	Orc,
	VampireFemale,
	VampireMale,
	Skull,
};

#endif // ENEMY_KIND_H
