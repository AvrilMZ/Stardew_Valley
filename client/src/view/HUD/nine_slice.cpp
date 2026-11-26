#include "nine_slice.h"

#include <algorithm>

#include "client/src/view/sprite_layout.h"

NineSlice::NineSlice(const Sprite &frame, int corner_px)
	: NineSlice(frame, corner_px, Tiles::SCALE)
{
}

NineSlice::NineSlice(const Sprite &frame, int corner_px, int scale)
	: frame(frame)
	, corner_px(corner_px)
	, scale(scale)
{
}

std::array<int, 4> NineSlice::cuts(int start, int size, int corner) const
{
	return { start, start + corner, start + size - corner, start + size };
}

int NineSlice::screen_corner(int dst_size) const
{
	return std::min(corner_px * scale, dst_size / 2);
}

NineSlice::Grid NineSlice::sheet_grid() const
{
	const SDL2pp::Rect &src = frame.src;
	return Grid{ cuts(src.x, src.w, corner_px),
		     cuts(src.y, src.h, corner_px) };
}

NineSlice::Grid NineSlice::screen_grid(const SDL2pp::Rect &dst) const
{
	return Grid{ cuts(dst.x, dst.w, screen_corner(dst.w)),
		     cuts(dst.y, dst.h, screen_corner(dst.h)) };
}

SDL2pp::Rect NineSlice::part(const Grid &grid, int col, int row) const
{
	return SDL2pp::Rect(grid.x[col], grid.y[row],
			    grid.x[col + 1] - grid.x[col],
			    grid.y[row + 1] - grid.y[row]);
}

void NineSlice::draw(Canvas &canvas, const SDL2pp::Rect &dst) const
{
	Grid sheet = sheet_grid();
	Grid screen = screen_grid(dst);

	for (int row = 0; row < parts; ++row) {
		for (int col = 0; col < parts; ++col) {
			SDL2pp::Rect to = part(screen, col, row);
			if (to.w <= 0 || to.h <= 0) {
				continue;
			}
			Sprite piece{ frame.texture, part(sheet, col, row) };
			canvas.draw(Drawable(piece, to));
		}
	}
}
