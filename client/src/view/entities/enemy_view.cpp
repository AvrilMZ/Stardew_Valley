#include "enemy_view.h"

#include <algorithm>

#include "client/src/view/sprite_layout.h"
#include "common/config.h"

EnemyView::EnemyView(const EnemyCatalog &catalog)
	: catalog(catalog)
	, ticks(0)
	, POSE_CONDITIONS({
		  { EnemyPose::HURT,
		    [](const EnemyState &enemy) { return enemy.hurt; } },
		  { EnemyPose::WALK,
		    [](const EnemyState &enemy) { return enemy.moving; } },
	  })
{
}

void EnemyView::update(uint64_t it)
{
	ticks += it;
}

EnemyPose EnemyView::pose_of(const EnemyState &enemy) const
{
	auto rule = std::find_if(
		POSE_CONDITIONS.begin(), POSE_CONDITIONS.end(),
		[this, &enemy](const PoseCondition &candidate) {
			return candidate.applies(enemy) &&
			       catalog.has_pose(enemy.kind, candidate.pose);
		});
	if (rule == POSE_CONDITIONS.end()) {
		return EnemyPose::IDLE;
	}
	return rule->pose;
}

int EnemyView::frame_of(const EnemyState &enemy, EnemyPose pose) const
{
	uint64_t elapsed_ms = ticks * MS_PER_SECOND / FPS;
	uint64_t step = elapsed_ms / SpriteSizes::Enemies::STEP_MS;
	return static_cast<int>(step % catalog.frames(enemy.kind, pose));
}

Drawable EnemyView::enemy_drawable(const EnemyState &enemy) const
{
	EnemyPose pose = pose_of(enemy);
	Sprite sprite = catalog.frame(enemy.kind, pose, frame_of(enemy, pose));
	int feet_x = Tiles::feet_x_px(enemy.coordinate.x);
	int feet_y = Tiles::feet_y_px(enemy.coordinate.y);
	SDL2pp::Rect dst = Tiles::place_on_feet(sprite, feet_x, feet_y);
	bool flip = enemy.direction == common::Direction::LEFT;
	return Drawable(sprite, dst, flip);
}

void EnemyView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const EnemyState &enemy : map.get_enemies()) {
		if (!enemy.alive) {
			continue;
		}
		if (!catalog.has_pose(enemy.kind, EnemyPose::IDLE)) {
			continue;
		}
		out.push_back(enemy_drawable(enemy));
	}
}
