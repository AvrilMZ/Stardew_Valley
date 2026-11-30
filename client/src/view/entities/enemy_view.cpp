#include "enemy_view.h"

#include <algorithm>
#include <set>
#include <vector>

#include "client/src/view/sprite_layout.h"
#include "common/config.h"

using SpriteSizes::Enemies::HEALTH_BAR_GAP_PX;
using SpriteSizes::Enemies::HEALTH_BAR_H_PX;
using SpriteSizes::Enemies::HEALTH_BAR_W_PX;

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

uint64_t EnemyView::elapsed_ms(uint64_t since) const
{
	return (ticks - since) * MS_PER_SECOND / FPS;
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
	uint64_t step = elapsed_ms(0) / SpriteSizes::Enemies::STEP_MS;
	return static_cast<int>(step % catalog.frames(enemy.kind, pose));
}

int EnemyView::death_frame(const EnemyState &enemy) const
{
	uint64_t step = elapsed_ms(death_ticks.at(enemy.id)) /
			SpriteSizes::Enemies::STEP_MS;
	uint64_t last = catalog.frames(enemy.kind, EnemyPose::DEATH) - 1;
	return static_cast<int>(std::min(step, last));
}

bool EnemyView::corpse_visible(const EnemyState &enemy) const
{
	auto death = death_ticks.find(enemy.id);
	if (death == death_ticks.end() ||
	    !catalog.has_pose(enemy.kind, EnemyPose::DEATH)) {
		return false;
	}
	uint64_t animation_ms = catalog.frames(enemy.kind, EnemyPose::DEATH) *
				SpriteSizes::Enemies::STEP_MS;
	return elapsed_ms(death->second) <
	       animation_ms + SpriteSizes::Enemies::CORPSE_MS;
}

void EnemyView::track_deaths(const MapState &map)
{
	std::set<uint32_t> dead;
	for (const EnemyState &enemy : map.get_enemies()) {
		if (!enemy.alive) {
			dead.insert(enemy.id);
		}
	}
	std::erase_if(death_ticks, [&dead](const auto &entry) {
		return dead.count(entry.first) == 0;
	});
	for (uint32_t id : dead) {
		death_ticks.try_emplace(id, ticks);
	}
}

Drawable EnemyView::enemy_drawable(const EnemyState &enemy) const
{
	EnemyPose pose = enemy.alive ? pose_of(enemy) : EnemyPose::DEATH;
	int frame = enemy.alive ? frame_of(enemy, pose) : death_frame(enemy);
	Sprite sprite = catalog.frame(enemy.kind, pose, frame);
	int feet_x = Tiles::feet_x_px(enemy.coordinate.x);
	int feet_y = Tiles::feet_y_px(enemy.coordinate.y);
	SDL2pp::Rect dst = Tiles::place_on_feet(sprite, feet_x, feet_y);
	bool flip = enemy.direction == common::Direction::LEFT;
	return Drawable(sprite, dst, flip);
}

bool EnemyView::has_health_bar(const EnemyState &enemy) const
{
	return enemy.alive && enemy.health < enemy.max_health &&
	       SpriteSizes::Enemies::NO_HEALTH_BAR.count(enemy.kind) == 0 &&
	       catalog.has_pose(enemy.kind, EnemyPose::IDLE);
}

HealthBar EnemyView::health_bar_of(const EnemyState &enemy) const
{
	SDL2pp::Rect body = enemy_drawable(enemy).dst;
	SDL2pp::Rect area(body.x + (body.w - HEALTH_BAR_W_PX) / 2,
			  body.y - HEALTH_BAR_GAP_PX - HEALTH_BAR_H_PX,
			  HEALTH_BAR_W_PX, HEALTH_BAR_H_PX);
	double fraction = static_cast<double>(enemy.health) / enemy.max_health;
	return HealthBar{ area, fraction };
}

void EnemyView::collect(const MapState &map, std::vector<Drawable> &out) const
{
	for (const EnemyState &enemy : map.get_enemies()) {
		if (!enemy.alive && !corpse_visible(enemy)) {
			continue;
		}
		if (!catalog.has_pose(enemy.kind, EnemyPose::IDLE)) {
			continue;
		}
		out.push_back(enemy_drawable(enemy));
	}
}

void EnemyView::collect_bars(const MapState &map,
			     std::vector<HealthBar> &out) const
{
	for (const EnemyState &enemy : map.get_enemies()) {
		if (has_health_bar(enemy)) {
			out.push_back(health_bar_of(enemy));
		}
	}
}

void EnemyView::update(const MapState &map, uint64_t it)
{
	ticks += it;
	track_deaths(map);
}
