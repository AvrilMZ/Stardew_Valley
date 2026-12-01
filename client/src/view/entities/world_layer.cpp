#include "world_layer.h"

#include <vector>

#include "client/src/view/sprite_layout.h"
#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/tiles.h"

using SpriteSizes::Enemies::HEALTH_BAR_BACK;
using SpriteSizes::Enemies::HEALTH_BAR_FILL;

using Layout::World::SEARCH_MARGIN_TILES;

WorldLayer::WorldLayer(Canvas &canvas, const WindowConfig &config,
		       const FarmerCatalog &farmers, const CropCatalog &crops,
		       const MineralCatalog &minerals,
		       const EnemyCatalog &enemies,
		       const AnimalCatalog &animals, const MapCatalog &maps,
		       const DecorationCatalog &decorations,
		       const DungeonCatalog &dungeon, const ItemCatalog &items)
	: canvas(canvas)
	, z_renderer(canvas)
	, map_view(canvas, maps, decorations)
	, camera(config.width, config.height,
		 Tiles::tile_to_px(SEARCH_MARGIN_TILES))
	, player_view(farmers)
	, crop_view(crops)
	, mineral_view(minerals)
	, enemy_view(enemies)
	, blood_view(enemies)
	, chest_lid_view(decorations)
	, animal_view(animals, items)
	, dungeon_view(dungeon)
{
}

void WorldLayer::set_map(const MapState &map)
{
	map_view.set_map(map);
	std::vector<Drawable> statics = map_view.get_elements();
	const std::vector<Drawable> &decorations = map_view.get_decorations();
	statics.insert(statics.end(), decorations.begin(), decorations.end());
	z_renderer.set_statics(statics);
	camera.set_map_size(map_view.width_px(), map_view.height_px());
}

math::Coordinate WorldLayer::tile_of(const SDL2pp::Point &world) const
{
	return math::Coordinate(Tiles::px_to_tile(world.x),
				Tiles::px_to_tile(world.y));
}

// Among overlapping sprites, the one in front (larger base_y) wins.
std::optional<Drawable> WorldLayer::top_at(const std::vector<Drawable> &items,
					   const SDL2pp::Point &world) const
{
	std::optional<Drawable> top;
	for (const Drawable &item : items) {
		bool in_front = !top.has_value() ||
				item.base_y() > top.value().base_y();

		// Los elementos usan su caja física; las entidades móviles, el sprite.
		const SDL2pp::Rect *area_ptr = &item.dst;
		if (item.hitbox.has_value()) {
			area_ptr = &item.hitbox.value();
		}

		const SDL2pp::Rect &area = *area_ptr;
		if (area.Contains(world) && in_front) {
			top = item;
		}
	}
	return top;
}

std::optional<math::Coordinate>
WorldLayer::entity_at(const SDL2pp::Point &world) const
{
	std::optional<Drawable> top = top_at(moving, world);
	if (!top.has_value()) {
		return std::nullopt;
	}
	const SDL2pp::Rect &dst = top.value().dst;
	return tile_of(SDL2pp::Point(dst.x + dst.w / 2, dst.y + dst.h - 1));
}

// Its hitbox is exactly its tile, unlike its sprite that grows upwards.
std::optional<math::Coordinate>
WorldLayer::decoration_at(const SDL2pp::Point &world) const
{
	std::optional<Drawable> top = top_at(map_view.get_decorations(), world);
	if (!top.has_value() || !top.value().hitbox.has_value()) {
		return std::nullopt;
	}
	const SDL2pp::Rect &tile = top.value().hitbox.value();
	return tile_of(SDL2pp::Point(tile.x, tile.y));
}

std::optional<math::Coordinate>
WorldLayer::element_at(const SDL2pp::Point &world) const
{
	std::optional<Drawable> top = top_at(map_view.get_elements(), world);
	if (!top.has_value()) {
		return std::nullopt;
	}
	const SDL2pp::Rect &dst = top.value().dst;
	return tile_of(SDL2pp::Point(dst.x, dst.y));
}

math::Coordinate WorldLayer::tile_at(int screen_x, int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));

	std::optional<math::Coordinate> entity = entity_at(world);
	if (entity.has_value()) {
		return entity.value();
	}

	std::optional<math::Coordinate> decoration = decoration_at(world);
	if (decoration.has_value()) {
		return decoration.value();
	}

	std::optional<math::Coordinate> element = element_at(world);
	if (element.has_value()) {
		return element.value();
	}

	return tile_of(world);
}

bool WorldLayer::is_ready_animal_at(int screen_x, int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));
	return top_at(ready_animals, world).has_value();
}

std::optional<uint16_t> WorldLayer::other_player_at(int screen_x,
						    int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));
	std::optional<PlayerBody> front;
	for (const PlayerBody &player : other_players) {
		bool in_front = !front.has_value() ||
				player.body.base_y() > front->body.base_y();
		if (player.body.dst.Contains(world) && in_front) {
			front = player;
		}
	}
	if (!front.has_value()) {
		return std::nullopt;
	}
	return front->id;
}

bool WorldLayer::is_other_player_at(int screen_x, int screen_y) const
{
	return other_player_at(screen_x, screen_y).has_value();
}

bool WorldLayer::is_decoration_at(int screen_x, int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));
	return decoration_at(world).has_value();
}

std::optional<int>
WorldLayer::player_feet_on_screen(const WorldState &state) const
{
	if (!state.players().has_local()) {
		return std::nullopt;
	}
	const Player &me = state.players().get_local();
	return Tiles::feet_y_px(me.get_y()) - camera.view_area().y;
}

SDL2pp::Point WorldLayer::player_head_on_screen(const Player &player) const
{
	const SDL2pp::Rect &view = camera.view_area();
	int body_px = SpriteSizes::Farmer::FRAME_H * Tiles::SCALE;
	return SDL2pp::Point(Tiles::feet_x_px(player.get_x()) - view.x,
			     Tiles::feet_y_px(player.get_y()) - body_px -
				     view.y);
}

void WorldLayer::follow_local_player(const WorldState &state)
{
	// TODO: corregir para evitar este checkeo
	if (!state.players().has_local())
		return;

	const Player &me = state.players().get_local();
	camera.follow(Tiles::feet_x_px(me.get_x()),
		      Tiles::feet_y_px(me.get_y()));
}

// The lists are rebuilt every frame from the state.
void WorldLayer::collect(const WorldState &state)
{
	soil.clear();
	crop_view.collect_soil(state.map(), soil);
	dungeon_view.collect_floor(state.map(), soil);
	blood_view.collect(soil);

	moving.clear();
	player_view.collect(state.players(), moving);
	crop_view.collect(state.map(), moving);
	mineral_view.collect(state.map(), moving);
	enemy_view.collect(state.map(), moving);
	animal_view.collect(state.map(), moving);
	animal_view.collect_bubbles(state.map(), moving);
	dungeon_view.collect(state.map(), moving);
	chest_lid_view.collect(moving);

	health_bars.clear();
	enemy_view.collect_bars(state.map(), health_bars);

	ready_animals.clear();
	animal_view.collect_ready(state.map(), ready_animals);

	other_players.clear();
	player_view.collect_others(state.players(), other_players);
}

void WorldLayer::update(const WorldState &state, uint64_t it,
			const SDL2pp::Point &screen)
{
	player_view.update(state.players(), it);
	crop_view.update(it);
	animal_view.update(it);
	enemy_view.update(state.map(), it);
	blood_view.update(state.map(), it);
	chest_lid_view.update(state.chest(), it);
	dungeon_view.update(it);
	camera.set_screen_size(screen.x, screen.y);
	follow_local_player(state);
	collect(state);
}

void WorldLayer::draw_flat(const std::vector<Drawable> &items)
{
	for (const Drawable &item : items) {
		if (camera.is_visible(item)) {
			canvas.draw(camera.project(item));
		}
	}
}

// The back is the whole bar; the fill covers the part of the health left.
void WorldLayer::draw_health_bars()
{
	for (const HealthBar &bar : health_bars) {
		SDL2pp::Rect back = camera.to_screen(bar.area);
		SDL2pp::Rect fill = back;
		fill.w = static_cast<int>(back.w * bar.fraction);
		canvas.fill(back, HEALTH_BAR_BACK);
		canvas.fill(fill, HEALTH_BAR_FILL);
	}
}

void WorldLayer::draw()
{
	map_view.draw_ground(camera);
	draw_flat(soil);
	z_renderer.render_in_z_order(moving, camera);
	draw_health_bars();
}
