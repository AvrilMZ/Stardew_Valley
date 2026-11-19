#ifndef __WORLD_VIEW_H__
#define __WORLD_VIEW_H__

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "common/math/coordinate.h"
#include "client/src/model/world_state.h"
#include "SDL/texture_manager.h"
#include "SDL/window_config.h"
#include "SDL/sprite_factory.h"
#include "catalogs/clothes_catalog.h"
#include "catalogs/farmer_catalog.h"
#include "catalogs/hud_catalog.h"
#include "catalogs/crop_catalog.h"
#include "catalogs/mineral_catalog.h"
#include "catalogs/enemy_catalog.h"

#include "HUD/chat_view.h"
#include "HUD/cursor_view.h"
#include "HUD/hotbar_view.h"
#include "HUD/status_view.h"
#include "HUD/vitals_view.h"
#include "entities/map_view.h"
#include "entities/player_view.h"
#include "entities/crop_view.h"
#include "entities/mineral_view.h"
#include "entities/enemy_view.h"
#include "render/camera.h"
#include "render/z_renderer.h"

class WorldView {
    private:
	SDL2pp::SDL sdl;
	SDL2pp::SDLImage image;
	SDL2pp::SDLTTF ttf;
	SDL2pp::Window window;
	SDL2pp::Renderer renderer;
	CursorView cursor;

	TextureManager texture_manager;
	SpriteFactory sprite_factory;
	ClothesCatalog clothes_catalog;
	FarmerCatalog farmer_catalog;
	ItemCatalog item_catalog;
	HudCatalog hud_catalog;
	CropCatalog crop_catalog;
	MineralCatalog mineral_catalog;
	EnemyCatalog enemy_catalog;

	ZRenderer z_renderer;
	MapView map_view;
	Camera camera;
	PlayerView player_view;
	HotbarView hotbar_view;
	StatusView status_view;
	VitalsView vitals_view;
	ChatView chat_view;
	CropView crop_view;
	MineralView mineral_view;
	EnemyView enemy_view;

	Uint32 window_flags(const WindowConfig &config) const;
	void update_screen_size();
	void follow_local_player(const WorldState &state);
	void place_hotbar(const WorldState &state);
	bool is_harvestable(const MapState &map,
			    const math::Coordinate &tile) const;
	void update_cursor(const WorldState &state);

	WorldView(const WorldView &) = delete;
	WorldView &operator=(const WorldView &) = delete;

    public:
	explicit WorldView(const WindowConfig &config);

	void set_fullscreen(bool on);
	void set_map(const MapState &map);
	void render(const WorldState &state, uint64_t it);

	math::Coordinate tile_at(int screen_x, int screen_y) const;

	~WorldView() = default;
};

#endif //__WORLD_VIEW_H__
