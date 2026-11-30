#include "enemy_catalog.h"

#include "client/src/view/sprite_layout.h"

namespace Enemies = SpriteSizes::Enemies;

EnemyCatalog::EnemyCatalog(SpriteFactory &factory)
	: factory(factory)
{
}

bool EnemyCatalog::has_pose(EnemyKind kind, EnemyPose pose) const
{
	auto look = Enemies::LOOKS.find(kind);
	if (look == Enemies::LOOKS.end()) {
		return false;
	}
	const auto &strips = look->second.strips;
	return strips.find(pose) != strips.end();
}

int EnemyCatalog::frames(EnemyKind kind, EnemyPose pose) const
{
	return Enemies::LOOKS.at(kind).strips.at(pose).frames;
}

Sprite EnemyCatalog::frame(EnemyKind kind, EnemyPose pose, int index) const
{
	const Enemies::Look &look = Enemies::LOOKS.at(kind);
	const Enemies::Strip &strip = look.strips.at(pose);
	return factory.from_rect(strip.sheet,
				 Tiles::strip_frame(index, look.cell_w,
						    look.frame));
}

bool EnemyCatalog::has_head(EnemyKind kind) const
{
	return Enemies::HEADS.find(kind) != Enemies::HEADS.end() &&
	       has_pose(kind, EnemyPose::IDLE);
}

Sprite EnemyCatalog::head(EnemyKind kind) const
{
	const Enemies::Strip &idle =
		Enemies::LOOKS.at(kind).strips.at(EnemyPose::IDLE);
	const SpriteSizes::SheetRect &rect = Enemies::HEADS.at(kind);
	return factory.from_rect(idle.sheet,
				 SDL2pp::Rect(rect.x, rect.y, rect.w, rect.h));
}

Sprite EnemyCatalog::blood(int frame) const
{
	int col = frame % Enemies::BLOOD_COLUMNS;
	int row = frame / Enemies::BLOOD_COLUMNS;
	SDL2pp::Rect src(col * Enemies::BLOOD_PX, row * Enemies::BLOOD_PX,
			 Enemies::BLOOD_PX, Enemies::BLOOD_PX);
	return factory.from_rect(Enemies::BLOOD, src);
}
