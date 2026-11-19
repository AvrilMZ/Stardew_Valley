#include "world_view.h"

#include <vector>

#include <SDL2/SDL_image.h>

#include "sprite_layout.h"
#include "view_constants.h"

using Layout::World::SEARCH_MARGIN_TILES;
using SpriteSizes::Crops::READY_STAGE;

WorldView::WorldView(const WindowConfig &config)
	: sdl(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
	, image(IMG_INIT_PNG)
	, window(config.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		 config.width, config.height, window_flags(config))
	, renderer(window, -1, SDL_RENDERER_ACCELERATED)
	, texture_manager(renderer)
	, sprite_factory(texture_manager)
	, clothes_catalog(sprite_factory)
	, farmer_catalog(sprite_factory, clothes_catalog)
	, item_catalog(sprite_factory)
	, hud_catalog(sprite_factory)
	, crop_catalog(sprite_factory)
	, mineral_catalog(sprite_factory)
	, enemy_catalog(sprite_factory)
	, z_renderer(renderer)
	, map_view(renderer, sprite_factory)
	, camera(config.width, config.height,
		 Tiles::tile_to_px(SEARCH_MARGIN_TILES))
	, player_view(farmer_catalog)
	, hotbar_view(renderer, item_catalog, hud_catalog, config.width,
		      config.height)
	, status_view(renderer, hud_catalog, config.width)
	, vitals_view(renderer, hud_catalog, config.width, config.height)
	, chat_view(renderer, hud_catalog, config.height)
	, crop_view(renderer, crop_catalog)
	, mineral_view(mineral_catalog)
	, enemy_view(enemy_catalog)
{
	window.Show();
}

void WorldView::set_fullscreen(bool on)
{
	window.SetFullscreen(on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

Uint32 WorldView::window_flags(const WindowConfig &config) const
{
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN;
	if (config.fullscreen)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	return flags;
}

// The window is resizable, so the size is read every frame.
void WorldView::update_screen_size()
{
	SDL2pp::Point size = renderer.GetOutputSize();
	camera.set_screen_size(size.x, size.y);
	hotbar_view.set_screen_size(size.x, size.y);
	status_view.set_screen_width(size.x);
	vitals_view.set_screen_size(size.x, size.y);
	chat_view.set_screen_size(size.x, size.y);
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

void WorldView::render(const WorldState &state, uint64_t it)
{
	renderer.SetDrawColor(WorldStyle::BACKGROUND);
	renderer.Clear();

	player_view.update(state.players(), it);
	update_screen_size();
	follow_local_player(state);
	map_view.draw_ground(camera);
	crop_view.draw_soil(state.map(), camera);

	std::vector<Drawable> moving;
	player_view.collect(state.players(), moving);
	crop_view.collect(state.map(), moving);
	mineral_view.collect(state.map(), moving);
	enemy_view.collect(state.map(), moving);
	z_renderer.render_in_z_order(moving, camera);

	place_hotbar(state);
	hotbar_view.draw(state.inventory());
	status_view.draw(state.get_game_time(), state.get_stats());
	vitals_view.draw(state.get_stats());
	chat_view.draw(state.chat());
	update_cursor(state);

	renderer.Present();
}
