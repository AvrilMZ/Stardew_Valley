#ifndef __WORLD_MAP_CONSTANTS_H__
#define __WORLD_MAP_CONSTANTS_H__

#include <map>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "client/src/view/constants/layout.h"
#include "client/src/view/constants/sprite_sizes.h"
#include "client/src/view/constants/style.h"
#include "client/src/view/constants/tiles.h"
#include "common/map/point_of_interest_kind.h"

// Constants of the world map, apart from the rest of the view. Its sprites
// stay with the others, in SpriteSizes::WorldMap.
//  - WorldMapText: names shown on hover.
//  - WorldMapStyle: how each point looks and the colors.
//  - Layout::WorldMap: sizes and spaces.

namespace WorldMapText
{
// Shown on hover.
inline const std::map<PointOfInterestKind, std::string> POINTS = {
	{ PointOfInterestKind::CommunityCenter, "Community Center" },
	{ PointOfInterestKind::DungeonEntrance, "Mines" },
};
} // namespace WorldMapText

namespace WorldMapStyle
{
// How a point of interest is shown.
enum class PointLook { MARKER, ICON, BUILDING };
inline const std::map<PointOfInterestKind, PointLook> POINT_LOOKS = {
	{ PointOfInterestKind::Merchant, PointLook::MARKER },
	{ PointOfInterestKind::DungeonEntrance, PointLook::ICON },
	{ PointOfInterestKind::CommunityCenter, PointLook::BUILDING },
};
// Until the server sends how a map looks.
inline const SDL2pp::Color FARM(96, 148, 64);
inline const SDL2pp::Color TOWN(196, 164, 112);
// Around the maps and the markers.
inline const SDL2pp::Color OUTLINE(70, 44, 24);
inline const SDL2pp::Color MERCHANT(230, 190, 60);
inline const SDL2pp::Color LOCAL_PLAYER(230, 40, 40);
inline const SDL2pp::Color OTHER_PLAYER(250, 250, 250);
} // namespace WorldMapStyle

namespace Layout
{
// World map: the farm and the town side by side, scaled to fit the screen.
namespace WorldMap
{
inline constexpr int PADDING_PX = HudStyle::BORDER_PX + 16;
inline constexpr int SCREEN_MARGIN_PX = 48;
// Between the farm and the town.
inline constexpr int GAP_PX = 24;
inline constexpr int BORDER_PX = Tiles::SCALE;
inline constexpr int CELL_PX = Tiles::SCALE;
inline constexpr int MERCHANT_RADIUS = 2;
inline constexpr int PLAYER_RADIUS = 3;
inline constexpr int OUTLINE_CELLS = 1;
// Players on the same spot are spread by this much.
inline constexpr int PLAYER_SPREAD_PX = 12;
inline constexpr int HOVER_PX = 18;
inline constexpr int ICON_PX = 2 * Tiles::TILE_PX;
} // namespace WorldMap
} // namespace Layout

#endif // __WORLD_MAP_CONSTANTS_H__
