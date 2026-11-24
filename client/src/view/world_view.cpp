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
	, hotbar_view(canvas,
		      window.get_fonts().get(HudStyle::FONT,
					     HudStyle::QUANTITY_FONT_PX),
		      item_catalog, hud_catalog)
	, clock_view(canvas,
		     window.get_fonts().get(HudStyle::FONT, HudStyle::FONT_PX),
		     hud_catalog)
	, gold_view(canvas, hud_catalog, clock_view)
	, vitals_view(canvas, hud_catalog)
	, chat_view(canvas,
		    window.get_fonts().get(HudStyle::CHAT_FONT,
					   HudStyle::CHAT_FONT_PX),
		    hud_catalog)
	, crop_view(canvas, crop_catalog)
	, mineral_view(mineral_catalog)
	, enemy_view(enemy_catalog)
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
	hotbar_view.set_on_top(feet_on_screen > hotbar_view.bottom_y());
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

void WorldView::update_hud(const WorldState &state, const SDL2pp::Point &screen)
{
	hotbar_view.update(state, screen);
	clock_view.update(state, screen);
	gold_view.update(state, screen);
	vitals_view.update(state, screen);
	chat_view.update(state, screen);
}

// The window is resizable, so the size is read every frame.
void WorldView::update(const WorldState &state, uint64_t it)
{
	SDL2pp::Point screen = canvas.screen_size();
	player_view.update(state.players(), it);
	camera.set_screen_size(screen.x, screen.y);
	follow_local_player(state);
	update_hud(state, screen);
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

void WorldView::draw_hud()
{
	hotbar_view.draw();
	clock_view.draw();
	gold_view.draw();
	vitals_view.draw();
	chat_view.draw();
}

void WorldView::render(const WorldState &state)
{
	canvas.clear(WorldStyle::BACKGROUND);
	draw_world(state);
	draw_hud();
	canvas.present();
}
