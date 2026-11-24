#include "world_view.h"

#include <vector>

#include "sprite_layout.h"
#include "view_constants.h"

using Layout::World::SEARCH_MARGIN_TILES;
using SpriteSizes::Crops::READY_STAGE;

WorldView::WorldView(GameWindow &window, const WindowConfig &config)
	: canvas(window.get_canvas())
	, sprite_factory(window.get_textures())
	, clothes_catalog(sprite_factory)
	, farmer_catalog(sprite_factory, clothes_catalog)
	, item_catalog(sprite_factory)
	, hud_catalog(sprite_factory)
	, crop_catalog(sprite_factory)
	, mineral_catalog(sprite_factory)
	, enemy_catalog(sprite_factory)
	, map_catalog(sprite_factory)
	, z_renderer(canvas)
	, map_view(canvas, map_catalog)
	, camera(config.width, config.height,
		 Tiles::tile_to_px(SEARCH_MARGIN_TILES))
	, player_view(farmer_catalog)
	, crop_view(canvas, crop_catalog)
	, mineral_view(mineral_catalog)
	, enemy_view(enemy_catalog)
	, hud(canvas, window.get_fonts(), item_catalog, hud_catalog)
{
}

void WorldView::set_map(const MapState &map)
{
	map_view.set_map(map);
	z_renderer.set_statics(map_view.get_elements());
	camera.set_map_size(map_view.width_px(), map_view.height_px());
}

math::Coordinate WorldView::tile_at(int screen_x, int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));
	return math::Coordinate(Tiles::px_to_tile(world.x),
				Tiles::px_to_tile(world.y));
}

void WorldView::follow_local_player(const WorldState &state)
{
	// TODO: corregir para evitar este checkeo
	if (!state.players().has_local())
		return;

	const Player &me = state.players().get_local();
	camera.follow(Tiles::feet_x_px(me.get_x()),
		      Tiles::feet_y_px(me.get_y()));
}

void WorldView::place_hotbar(const WorldState &state)
{
	if (!state.players().has_local())
		return;

	const Player &me = state.players().get_local();
	int feet_on_screen =
		Tiles::feet_y_px(me.get_y()) - camera.view_area().y;
	hud.place_hotbar(feet_on_screen);
}

bool WorldView::is_harvestable(const MapState &map,
			       const math::Coordinate &tile) const
{
	auto tilled = map.tilled_at(tile);
	return tilled && !tilled->crop_id.empty() &&
	       tilled->stage == READY_STAGE;
}

void WorldView::update_cursor(const WorldState &state)
{
	int x = 0;
	int y = 0;
	SDL_GetMouseState(&x, &y);

	bool ready = is_harvestable(state.map(), tile_at(x, y));
	cursor.set(ready ? CursorType::HARVEST : CursorType::DEFAULT);
}

// The window is resizable, so the size is read every frame.
void WorldView::update(const WorldState &state, uint64_t it)
{
	SDL2pp::Point screen = canvas.screen_size();
	player_view.update(state.players(), it);
	camera.set_screen_size(screen.x, screen.y);
	follow_local_player(state);
	hud.update(state, screen);
	place_hotbar(state);
	update_cursor(state);
}

void WorldView::draw_world(const WorldState &state)
{
	map_view.draw_ground(camera);
	crop_view.draw_soil(state.map(), camera);

	std::vector<Drawable> moving;
	player_view.collect(state.players(), moving);
	crop_view.collect(state.map(), moving);
	mineral_view.collect(state.map(), moving);
	enemy_view.collect(state.map(), moving);
	z_renderer.render_in_z_order(moving, camera);
}

void WorldView::render(const WorldState &state)
{
	canvas.clear(WorldStyle::BACKGROUND);
	draw_world(state);
	hud.draw();
	canvas.present();
}
