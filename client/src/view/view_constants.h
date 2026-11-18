#ifndef __VIEW_CONSTANTS_H__
#define __VIEW_CONSTANTS_H__

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map_sheet.h"
#include "client/src/model/actions/tool_action.h"

// Every constant of the view, grouped by namespace:
//  - Sheets: image files, relative to the assets folder.
//  - Tiles: size of a tile and scale of the whole game.
//  - SpriteSizes: where each sprite is inside its sheet.
//  - HudStyle: font, colors and frame of the HUD.
//  - WorldStyle: colors of the world.
//  - Layout: where each part of the screen goes.

namespace Sheets
{
inline const std::string FARMER = "farmer/farmer_base.png";
inline const std::string TOOLS = "tools/tools.png";
inline const std::string WEAPONS = "tools/weapons.png";
inline const std::string CURSORS = "hud/cursors.png";
inline const std::string HUD_PANELS = CURSORS;
inline const std::string HUD_SLOTS = "hud/menutiles.png";
inline const std::string GROUND = "Farm/Environment/ground_01_16x16.png";
inline const std::string CROPS = "Farm/crops/crops.png";
inline const std::string SPRING_CROPS = "Farm/Crops/Spring_Crops.png";
inline const std::string ORE = "Caverns/Mining/ore.png";
inline const std::string EGG = "Farm/Animals/egg.png";
inline const std::string MILK = "Farm/Animals/milk.png";
inline const std::string CHICKEN = "Farm/Animals/Chicken_Red.png";
inline const std::string COW = "Farm/Animals/Female_Cow_Brown.png";
inline const std::string CHEST = "Misc/chest.png";
inline const std::string CHAT = "hud/chat_box.png";

inline const std::map<MapSheet, std::string> MAP = {
	{ MapSheet::TILESETS,
	  "Farm/Environment/Environment-Stardew-Valley-Tilesets.png" },
	{ MapSheet::WALLS_AND_FLOORS,
	  "Farm/Environment/Tilesets-WallsAndFloors.png" },
	{ MapSheet::FENCE, "Farm/Environment/Fence.png" },
	{ MapSheet::FURNITURE, "Farm/Environment/Tilesets_Furniture.png" },
	{ MapSheet::TREES, "Farm/Environment/Environment-Trees.png" },
	{ MapSheet::CABINS, "Farm/Environment/Tilesets_Cabins.png" },
	{ MapSheet::TOWN_BUILDINGS,
	  "Market/World/StardewValley/PelicanTown_Buildings.png" },
	{ MapSheet::NPC_CLINT, "Market/NPCs/NPC_Clint.png" },
	{ MapSheet::NPC_MARNIE, "Market/NPCs/NPC_Marnie.png" },
	{ MapSheet::NPC_PIERRE, "Market/NPCs/NPC_Pierre.png" },
	{ MapSheet::NPC_ROBIN, "Market/NPCs/NPC_Robin.png" },
	{ MapSheet::GRASS, "Farm/Environment/Environment-Grass.png" },
	{ MapSheet::DUNGEON, "Caverns/Environment/Dungeon_Tileset.png" },
};
} // namespace Sheets

namespace Tiles
{
inline constexpr int TILE_PX = 16;
inline constexpr int SCALE = 3;
// Size on screen of one tile.
inline constexpr int PX_PER_TILE = TILE_PX * SCALE;
} // namespace Tiles

namespace SpriteSizes
{
struct SheetCell {
	int col;
	int row;
};

struct SheetRect {
	int x;
	int y;
	int w;
	int h;
};

struct SheetPoint {
	int x;
	int y;
};

inline const SDL2pp::Color BACKGROUND(0, 0, 0);

namespace Farmer
{
inline constexpr int FRAME_W = 16;
inline constexpr int FRAME_H = 32;
inline constexpr int ARMS_OFFSET_PX = 96;
inline const std::vector<int> WALK_COLUMNS = { 0, 1, 0, 2 };
inline constexpr uint32_t STEP_MS = 133;
} // namespace Farmer

// Script of each tool animation: what to draw on every step of the swing.
// Starting values: offsets and angles are meant to be tuned in game.
namespace ToolUse
{
inline constexpr uint32_t STEP_MS = 100;

struct Step {
	// Pose of body and arms in the farmer sheet.
	SheetCell farmer;
	// Tool sprite inside its sheet.
	SheetRect tool;
	// Tool position (sheet px, unscaled) from the body's top-left corner.
	SheetPoint offset;
	// Rotation in degrees.
	double angle;
	// Drawn behind the body.
	bool behind;
};

// Rows of the base tier in tools.png (16x32 poses).
inline constexpr int HOE_Y = 16;
inline constexpr int PICKAXE_Y = 80;
// Columns of the poses of a long tool.
inline constexpr int RAISED_X = 0;
inline constexpr int FRONT_X = 16;
inline constexpr int SIDE_X = 32;
inline constexpr int LONG_W = 16;
inline constexpr int LONG_H = 32;

// Watering can (16x16) poses in tools.png.
inline constexpr SheetRect CAN_FRONT{ 0, 224, 16, 16 };
inline constexpr SheetRect CAN_TILTED{ 16, 224, 16, 16 };
inline constexpr SheetRect CAN_SIDE{ 32, 224, 16, 16 };
inline constexpr SheetRect CAN_POURING{ 48, 224, 16, 16 };
inline constexpr SheetRect CAN_BACK{ 64, 224, 16, 16 };

inline constexpr SheetRect SWORD{ 0, 0, 16, 16 };

inline constexpr SheetRect long_tool(int x, int tool_y)
{
	return SheetRect{ x, tool_y, LONG_W, LONG_H };
}

// Hoe and pickaxe share the same swing; only the tool row changes.
inline std::vector<Step> swing_down(int tool_y)
{
	SheetRect raised = long_tool(RAISED_X, tool_y);
	SheetRect front = long_tool(FRONT_X, tool_y);
	return {
		{ { 0, 11 }, raised, { 0, -10 }, 0.0, false },
		{ { 1, 11 }, raised, { 0, -12 }, 0.0, false },
		{ { 2, 11 }, front, { 0, 0 }, 0.0, false },
		{ { 3, 11 }, front, { 0, 6 }, 0.0, false },
		{ { 4, 11 }, front, { 0, 6 }, 0.0, false },
	};
}

// Drawn facing right; mirrored for left.
inline std::vector<Step> swing_side(int tool_y)
{
	SheetRect side = long_tool(SIDE_X, tool_y);
	return {
		{ { 0, 8 }, side, { -4, -10 }, -30.0, false },
		{ { 1, 8 }, side, { -2, -12 }, 0.0, false },
		{ { 2, 8 }, side, { 4, -6 }, 45.0, false },
		{ { 3, 8 }, side, { 8, 2 }, 90.0, false },
		{ { 4, 8 }, side, { 8, 2 }, 90.0, false },
	};
}

inline std::vector<Step> swing_up(int tool_y)
{
	SheetRect raised = long_tool(RAISED_X, tool_y);
	return {
		{ { 0, 6 }, raised, { 0, -10 }, 0.0, true },
		{ { 1, 6 }, raised, { 0, -12 }, 0.0, true },
		{ { 2, 6 }, raised, { 0, -8 }, 0.0, true },
		{ { 3, 10 }, raised, { 0, -4 }, 0.0, true },
		{ { 2, 10 }, raised, { 0, -4 }, 0.0, true },
	};
}

// Sheet that holds each tool.
inline const std::map<ToolAction, std::string> SHEET = {
	{ ToolAction::TILL, Sheets::TOOLS },
	{ ToolAction::WATER, Sheets::TOOLS },
	{ ToolAction::MINE, Sheets::TOOLS },
	{ ToolAction::ATTACK, Sheets::WEAPONS },
};

// Key: { action, direction row (0 down, 1 side, 2 up) }.
inline const std::map<std::pair<ToolAction, int>, std::vector<Step> > STEPS = {
	{ { ToolAction::TILL, 0 }, swing_down(HOE_Y) },
	{ { ToolAction::TILL, 1 }, swing_side(HOE_Y) },
	{ { ToolAction::TILL, 2 }, swing_up(HOE_Y) },

	{ { ToolAction::MINE, 0 }, swing_down(PICKAXE_Y) },
	{ { ToolAction::MINE, 1 }, swing_side(PICKAXE_Y) },
	{ { ToolAction::MINE, 2 }, swing_up(PICKAXE_Y) },

	{ { ToolAction::WATER, 0 },
	  {
		  { { 0, 9 }, CAN_FRONT, { 0, 14 }, 0.0, false },
		  { { 1, 9 }, CAN_TILTED, { 0, 16 }, 0.0, false },
		  { { 1, 9 }, CAN_TILTED, { 0, 16 }, 0.0, false },
	  } },
	{ { ToolAction::WATER, 1 },
	  {
		  { { 4, 9 }, CAN_SIDE, { 8, 12 }, 0.0, false },
		  { { 5, 9 }, CAN_POURING, { 10, 12 }, 0.0, false },
		  { { 5, 9 }, CAN_POURING, { 10, 12 }, 0.0, false },
	  } },
	{ { ToolAction::WATER, 2 },
	  {
		  { { 2, 10 }, CAN_BACK, { 0, 8 }, 0.0, true },
		  { { 3, 10 }, CAN_BACK, { 0, 6 }, 0.0, true },
		  { { 3, 10 }, CAN_BACK, { 0, 6 }, 0.0, true },
	  } },

	{ { ToolAction::ATTACK, 0 },
	  {
		  { { 0, 4 }, SWORD, { 10, 8 }, -45.0, false },
		  { { 1, 4 }, SWORD, { 8, 14 }, 0.0, false },
		  { { 2, 4 }, SWORD, { 4, 18 }, 45.0, false },
		  { { 3, 4 }, SWORD, { 0, 20 }, 90.0, false },
		  { { 4, 4 }, SWORD, { -4, 18 }, 135.0, false },
		  { { 5, 4 }, SWORD, { -6, 14 }, 180.0, false },
	  } },
	{ { ToolAction::ATTACK, 1 },
	  {
		  { { 0, 5 }, SWORD, { 2, -4 }, -90.0, true },
		  { { 1, 5 }, SWORD, { 8, -2 }, -45.0, false },
		  { { 2, 5 }, SWORD, { 12, 4 }, 0.0, false },
		  { { 3, 5 }, SWORD, { 12, 10 }, 45.0, false },
		  { { 4, 5 }, SWORD, { 10, 16 }, 90.0, false },
		  { { 5, 5 }, SWORD, { 6, 18 }, 135.0, false },
	  } },
	{ { ToolAction::ATTACK, 2 },
	  {
		  { { 0, 6 }, SWORD, { -6, 2 }, -135.0, true },
		  { { 1, 6 }, SWORD, { -4, -4 }, -90.0, true },
		  { { 2, 6 }, SWORD, { 0, -8 }, -45.0, true },
		  { { 3, 6 }, SWORD, { 4, -8 }, 0.0, true },
		  { { 4, 6 }, SWORD, { 8, -4 }, 45.0, true },
		  { { 5, 6 }, SWORD, { 10, 2 }, 90.0, true },
	  } },
};
} // namespace ToolUse

namespace ItemIcons
{
inline constexpr SheetRect HOE{ 80, 32, 16, 16 };
inline constexpr SheetRect WATERING_CAN{ 32, 224, 16, 16 };
inline constexpr SheetRect PICKAXE{ 80, 96, 16, 16 };
inline constexpr SheetRect SWORD{ 0, 0, 16, 16 };

inline constexpr SheetRect STRAWBERRY_SEED{ 112, 16, 16, 16 };
inline constexpr SheetRect GREEN_ONION_SEED{ 112, 48, 16, 16 };
inline constexpr SheetRect POTATO_SEED{ 112, 80, 16, 16 };
inline constexpr SheetRect PUMPKIN_SEED{ 0, 304, 16, 16 };

inline constexpr SheetRect STRAWBERRY{ 128, 16, 16, 16 };
inline constexpr SheetRect GREEN_ONION{ 128, 48, 16, 16 };
inline constexpr SheetRect POTATO{ 128, 80, 16, 16 };
inline constexpr SheetRect PUMPKIN{ 96, 304, 16, 16 };

inline constexpr SheetRect SILVER{ 100, 17, 10, 10 };
inline constexpr SheetRect COAL{ 100, 49, 10, 10 };
inline constexpr SheetRect LAPIS_LAZULI{ 100, 81, 10, 10 };
inline constexpr SheetRect GOLD{ 100, 113, 10, 10 };

inline constexpr SheetRect EGG{ 0, 0, 10, 11 };
inline constexpr SheetRect MILK{ 0, 0, 10, 12 };
inline constexpr SheetRect CHICKEN{ 0, 0, 16, 16 };
inline constexpr SheetRect COW{ 3, 10, 22, 22 };
inline constexpr SheetRect CHEST{ 8, 1, 15, 15 };
} // namespace ItemIcons

namespace OreRocks
{
inline constexpr SheetRect SILVER{ 4, 2, 26, 25 };
inline constexpr SheetRect COAL{ 4, 34, 26, 25 };
inline constexpr SheetRect LAPIS_LAZULI{ 4, 66, 26, 25 };
inline constexpr SheetRect GOLD{ 4, 98, 26, 25 };
} // namespace OreRocks

namespace Cursor
{
inline constexpr int CELL_PX = 16;
inline constexpr int HOTSPOT_PX = 0; // tip of the arrow: top-left corner
inline constexpr SheetCell DEFAULT{ 0, 0 };
inline constexpr SheetCell HARVEST{ 6, 0 };
} // namespace Cursor

namespace Hud
{
inline constexpr SheetRect PANEL{ 384, 373, 18, 18 };
// Corner of the 9-slice: a third of the box.
inline constexpr int PANEL_CORNER_PX = 6;
inline constexpr int PANEL_BORDER_PX = 5;

inline constexpr int SLOT_PX = 64;
inline constexpr SheetRect SLOT{ 128, 128, SLOT_PX, SLOT_PX };
inline constexpr int SLOT_DIVIDER_PX = 4;
inline constexpr SheetRect SELECTED_SLOT{ 0, 896, SLOT_PX, SLOT_PX };
inline constexpr int SELECTED_SLOT_CORNER_PX = 4;

inline constexpr SheetRect CLOCK{ 333, 431, 71, 43 };
inline constexpr SheetRect CLOCK_DATE_BAND{ 27, 4, 40, 11 };
inline constexpr SheetRect CLOCK_TIME_BAND{ 27, 28, 40, 11 };
inline constexpr SheetRect CLOCK_HAND{ 324, 477, 7, 19 };
inline constexpr SheetPoint CLOCK_HAND_ORIGIN{ 3, 17 };
inline constexpr SheetPoint CLOCK_HAND_PIVOT{ 22, 22 };

inline constexpr SheetRect MONEY_BOX{ 340, 472, 65, 17 };
inline constexpr SheetPoint MONEY_BOX_OFFSET{ 7, 43 };
inline constexpr int MONEY_CELLS = 8;
inline constexpr SheetPoint MONEY_FIRST_CELL{ 10, 6 };
inline constexpr int MONEY_CELL_STEP = 6;
inline constexpr SheetRect MONEY_DIGIT{ 286, 502, 5, 8 };

inline constexpr SheetRect ENERGY_BAR{ 256, 408, 12, 56 };
inline constexpr SheetRect HEALTH_BAR{ 268, 408, 12, 56 };
inline constexpr SheetRect BAR_FILL{ 3, 13, 6, 41 };
} // namespace Hud

namespace Chat
{
inline constexpr SheetRect INPUT_BOX{ 0, 0, 75, 14 };
inline constexpr SheetRect HISTORY_BOX{ 0, 14, 75, 57 };
inline constexpr int CORNER_PX = 4;
} // namespace Chat

namespace Ground
{
inline constexpr SheetCell GRASS{ 2, 2 };
inline constexpr SheetCell TILLED{ 3, 12 };
inline constexpr SheetCell WATERED{ 3, 14 };
} // namespace Ground

namespace Crops
{
inline constexpr int FRAME_W = 16;
inline constexpr int FRAME_H = 32;
inline constexpr int STAGES = 5;
inline constexpr int FLAT_STAGES = 1;

struct CropFrames {
	SheetPoint origin;
	std::array<int, STAGES> stage_frames;
};

inline const std::map<std::string, CropFrames> FRAMES = {
	{ "strawberry", { { 0, 576 }, { 0, 2, 3, 5, 6 } } },
	{ "green_onion", { { 0, 64 }, { 0, 2, 3, 4, 5 } } },
	{ "potato", { { 128, 32 }, { 0, 2, 3, 5, 6 } } },
	{ "pumpkin", { { 0, 288 }, { 0, 2, 3, 5, 6 } } },
};
} // namespace Crops
} // namespace SpriteSizes

namespace HudStyle
{
inline const std::string FONT = "fonts/Press_Start_2P/PressStart2P-Regular.ttf";
inline const std::string CHAT_FONT = "fonts/pixel_operator/PixelOperator.ttf";
inline constexpr int FONT_PX = 16;
inline constexpr int CHAT_FONT_PX = 28;

inline const std::string DAY_LABEL = "Day";

inline const SDL2pp::Color TEXT(86, 22, 12);
inline const SDL2pp::Color CHAT_TEXT(230, 230, 210);
inline const SDL2pp::Color HEALTH(200, 40, 40);
inline const SDL2pp::Color ENERGY(90, 180, 60);

inline constexpr int BORDER_PX =
	SpriteSizes::Hud::PANEL_BORDER_PX * Tiles::SCALE;
} // namespace HudStyle

namespace WorldStyle
{
inline const SDL2pp::Color BACKGROUND(0, 0, 0);
} // namespace WorldStyle

namespace Layout
{
// Space between the HUD and the edges of the window.
inline constexpr int SCREEN_MARGIN_PX = 10;

namespace World
{
// How far (in tiles) beyond the view the camera looks for things to draw.
inline constexpr int SEARCH_MARGIN_TILES = 2;
} // namespace World

namespace Mining
{
inline constexpr int ROCK_W_PX = Tiles::PX_PER_TILE;
inline constexpr int ROCK_H_PX = ROCK_W_PX * SpriteSizes::OreRocks::GOLD.h /
				 SpriteSizes::OreRocks::GOLD.w;
inline constexpr int ROCK_OFFSET_X_PX = (Tiles::PX_PER_TILE - ROCK_W_PX) / 2;
} // namespace Mining

namespace Hotbar
{
inline constexpr int SLOT_PX = SpriteSizes::Hud::SLOT_PX;
inline constexpr int GAP_PX = 0;
inline constexpr int ICON_PX = Tiles::PX_PER_TILE;
inline constexpr int QUANTITY_MARGIN_PX = 6;
} // namespace Hotbar

namespace Clock
{
inline constexpr int DAY_START_MINUTES = 6 * 60;
inline constexpr int DAY_LENGTH_MINUTES = 20 * 60;
inline constexpr double HAND_START_DEG = 180.0;
inline constexpr double HAND_SWEEP_DEG = 180.0;
} // namespace Clock

namespace Vitals
{
inline constexpr int BAR_GAP_PX = 6;
inline constexpr int BAR_W = SpriteSizes::Hud::HEALTH_BAR.w * Tiles::SCALE;
inline constexpr int BAR_H = SpriteSizes::Hud::HEALTH_BAR.h * Tiles::SCALE;
} // namespace Vitals

namespace Chat
{
inline constexpr int WIDTH_PX = 640;
inline constexpr int PADDING_PX = 12;
inline constexpr int LINE_GAP_PX = 0;
inline constexpr int LINE_HEIGHT_PX = HudStyle::CHAT_FONT_PX + LINE_GAP_PX;
inline const std::string EMPTY_INPUT = "|";
} // namespace Chat

} // namespace Layout

#endif // __VIEW_CONSTANTS_H__
