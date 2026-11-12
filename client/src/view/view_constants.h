#ifndef __VIEW_CONSTANTS_H__
#define __VIEW_CONSTANTS_H__

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "common/map_sheet.h"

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

namespace ItemIcons
{
inline constexpr SheetCell SHOVEL{ 5, 2 };
inline constexpr SheetCell WATERING_CAN{ 2, 14 };
inline constexpr SheetCell PICKAXE{ 5, 6 };
inline constexpr SheetCell SWORD{ 0, 0 };
} // namespace ItemIcons

// hud/cursors.png: first row, 16x16 cells.
namespace Cursor
{
inline constexpr int CELL_PX = 16;
inline constexpr int HOTSPOT_PX = 0; // tip of the arrow: top-left corner
inline constexpr SheetCell DEFAULT{ 0, 0 }; // arrow
inline constexpr SheetCell HARVEST{ 6, 0 }; // arrow with a green leaf
} // namespace Cursor

namespace Hud
{
// hud/cursors.png: brown box of the game's menus. Drawn as a 9-slice.
inline constexpr SheetRect PANEL{ 384, 373, 18, 18 };
// Corner of the 9-slice: a third of the box.
inline constexpr int PANEL_CORNER_PX = 6;
// Thickness of the box's frame: the content goes inside it.
inline constexpr int PANEL_BORDER_PX = 5;

// hud/menutiles.png: 64x64 tiles that are already at screen size, so they
// are not multiplied by SCALE.
inline constexpr int SLOT_PX = 64;
// Tile 10: frame of an inventory slot (transparent inside).
inline constexpr SheetRect SLOT{ 128, 128, SLOT_PX, SLOT_PX };
// The slot frame is not symmetric: its left and bottom edges are light and
// its top and right edges are a dark line of SLOT_DIVIDER_PX. Next to each
// other, the dark lines are what separates the slots, so a slot looks like
// the space between the dark line of the slot on its left and its own.
inline constexpr int SLOT_DIVIDER_PX = 4;
// Tile 56: red frame of the selected slot (transparent inside). Drawn as a
// 9-slice over the dark lines around the slot, so its corners are as big as
// its border.
inline constexpr SheetRect SELECTED_SLOT{ 0, 896, SLOT_PX, SLOT_PX };
inline constexpr int SELECTED_SLOT_CORNER_PX = 4;

// hud/cursors.png: clock of the top-right corner. Positions inside the clock
// are relative to its top-left corner.
inline constexpr SheetRect CLOCK{ 333, 431, 71, 43 };
// Inside of the top band (the date) and of the bottom band (the time).
inline constexpr SheetRect CLOCK_DATE_BAND{ 27, 4, 40, 11 };
inline constexpr SheetRect CLOCK_TIME_BAND{ 27, 28, 40, 11 };
// Hand of the dial. It turns around CLOCK_HAND_ORIGIN (a point of the hand),
// which is placed on CLOCK_HAND_PIVOT (a point of the clock).
inline constexpr SheetRect CLOCK_HAND{ 324, 477, 7, 19 };
inline constexpr SheetPoint CLOCK_HAND_ORIGIN{ 3, 17 };
inline constexpr SheetPoint CLOCK_HAND_PIVOT{ 22, 22 };

// Box for the gold, hanging below the clock.
inline constexpr SheetRect MONEY_BOX{ 340, 472, 65, 17 };
inline constexpr SheetPoint MONEY_BOX_OFFSET{ 7, 43 }; // from the clock
// Row of 8 cells inside the box, one digit per cell. Each cell is 5 px wide
// and is followed by a 1 px divider. MONEY_FIRST_CELL is where the digit of
// the first cell goes, relative to the box.
inline constexpr int MONEY_CELLS = 8;
inline constexpr SheetPoint MONEY_FIRST_CELL{ 10, 6 };
inline constexpr int MONEY_CELL_STEP = 6;
// Digits of the money dial of the game: a column with the 9 on top and the 0
// at the bottom, 5x8 each. MONEY_DIGIT is the 0; each digit is
// MONEY_DIGIT.h above the previous one. They are white, so they are tinted.
inline constexpr SheetRect MONEY_DIGIT{ 286, 502, 5, 8 };

// Vertical bars with their letter on top. The fill area is relative to the
// top-left corner of a bar and is the same for both.
inline constexpr SheetRect ENERGY_BAR{ 256, 408, 12, 56 };
inline constexpr SheetRect HEALTH_BAR{ 268, 408, 12, 56 };
inline constexpr SheetRect BAR_FILL{ 3, 13, 6, 41 };
} // namespace Hud

namespace Ground
{
inline constexpr SheetCell GRASS{ 2, 2 };
} // namespace Ground
} // namespace SpriteSizes

namespace HudStyle
{
inline const std::string FONT = "fonts/PressStart2P-Regular.ttf";
inline constexpr int FONT_PX = 16;

inline const std::string DAY_LABEL = "Day";

inline const SDL2pp::Color TEXT(86, 22, 12);
inline const SDL2pp::Color HEALTH(200, 40, 40);
inline const SDL2pp::Color ENERGY(90, 180, 60);

// Thickness on screen of the frame of a HUD panel: content drawn closer than
// this to the edge of the panel would cover the frame.
inline constexpr int BORDER_PX =
	SpriteSizes::Hud::PANEL_BORDER_PX * Tiles::SCALE;
} // namespace HudStyle

namespace WorldStyle
{
// Color of everything without a tile: the outside of a house and the space
// around a map smaller than the window.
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

namespace Hotbar
{
inline constexpr int SLOT_PX = SpriteSizes::Hud::SLOT_PX;
inline constexpr int GAP_PX = 0;
// Item icons are drawn at the same scale as the world, centered in the slot.
inline constexpr int ICON_PX = Tiles::PX_PER_TILE;
// Space between the quantity and the bottom-right corner of the slot.
inline constexpr int QUANTITY_MARGIN_PX = 6;
} // namespace Hotbar

namespace Clock
{
// The day goes from 6:00 to 2:00 of the next day (20 hours). The hand starts
// pointing down and turns half a circle along the day.
inline constexpr int DAY_START_MINUTES = 6 * 60;
inline constexpr int DAY_LENGTH_MINUTES = 20 * 60;
inline constexpr double HAND_START_DEG = 180.0;
inline constexpr double HAND_SWEEP_DEG = 180.0;
} // namespace Clock

namespace Vitals
{
inline constexpr int BAR_GAP_PX = 6;
// The bars are drawn at their size in the sheet, scaled like the world.
inline constexpr int BAR_W = SpriteSizes::Hud::HEALTH_BAR.w * Tiles::SCALE;
inline constexpr int BAR_H = SpriteSizes::Hud::HEALTH_BAR.h * Tiles::SCALE;
} // namespace Vitals
} // namespace Layout

#endif // __VIEW_CONSTANTS_H__
