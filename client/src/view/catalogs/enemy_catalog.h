#ifndef __ENEMY_CATALOG_H__
#define __ENEMY_CATALOG_H__

#include "client/src/view/SDL/sprite.h"
#include "client/src/view/SDL/sprite_factory.h"
#include "common/enemy_kind.h"
#include "client/src/view/animation/enemy_pose.h"

// Sprite catalog for the enemies: one strip of frames per pose.
class EnemyCatalog {
    private:
	SpriteFactory &factory;

	EnemyCatalog(const EnemyCatalog &) = delete;
	EnemyCatalog &operator=(const EnemyCatalog &) = delete;

    public:
	explicit EnemyCatalog(SpriteFactory &factory);

	bool has_pose(EnemyKind kind, EnemyPose pose) const;
	int frames(EnemyKind kind, EnemyPose pose) const;
	Sprite frame(EnemyKind kind, EnemyPose pose, int index) const;

	bool has_head(EnemyKind kind) const;
	// The head of the enemy standing still, for icons.
	Sprite head(EnemyKind kind) const;
	// Frame of the blood sheet, numbered row by row.
	Sprite blood(int frame) const;

	~EnemyCatalog() = default;
};

#endif // __ENEMY_CATALOG_H__
