#include "world_layer.h"

#include "client/src/view/sprite_layout.h"
#include "client/src/view/view_constants.h"

using Layout::World::SEARCH_MARGIN_TILES;

WorldLayer::WorldLayer(Canvas &canvas, const WindowConfig &config,
		       const FarmerCatalog &farmers, const CropCatalog &crops,
		       const MineralCatalog &minerals,
		       const EnemyCatalog &enemies, const MapCatalog &maps)
	: canvas(canvas)
	, z_renderer(canvas)
	, map_view(canvas, maps)
	, camera(config.width, config.height,
		 Tiles::tile_to_px(SEARCH_MARGIN_TILES))
	, player_view(farmers)
	, crop_view(crops)
	, mineral_view(minerals)
	, enemy_view(enemies)
{
}

void WorldLayer::set_map(const MapState &map)
{
	map_view.set_map(map);
	z_renderer.set_statics(map_view.get_elements());
	camera.set_map_size(map_view.width_px(), map_view.height_px());
}

math::Coordinate WorldLayer::tile_at(int screen_x, int screen_y) const
{
	SDL2pp::Point world =
		camera.to_world(SDL2pp::Point(screen_x, screen_y));
	return math::Coordinate(Tiles::px_to_tile(world.x),
				Tiles::px_to_tile(world.y));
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

	moving.clear();
	player_view.collect(state.players(), moving);
	crop_view.collect(state.map(), moving);
	mineral_view.collect(state.map(), moving);
	enemy_view.collect(state.map(), moving);
}

void WorldLayer::update(const WorldState &state, uint64_t it,
			const SDL2pp::Point &screen)
{
	player_view.update(state.players(), it);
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

void WorldLayer::draw()
{
	map_view.draw_ground(camera);
	draw_flat(soil);
	z_renderer.render_in_z_order(moving, camera);
}
