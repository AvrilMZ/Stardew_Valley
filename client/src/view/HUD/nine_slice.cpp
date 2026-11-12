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

void NineSlice::draw(SDL2pp::Renderer &renderer, const SDL2pp::Rect &dst) const
{
	const SDL2pp::Rect &src = frame.src;

	std::array<int, 4> src_x = cuts(src.x, src.w, corner_px);
	std::array<int, 4> src_y = cuts(src.y, src.h, corner_px);
	std::array<int, 4> dst_x = cuts(dst.x, dst.w, screen_corner(dst.w));
	std::array<int, 4> dst_y = cuts(dst.y, dst.h, screen_corner(dst.h));

	for (int row = 0; row < 3; ++row) {
		for (int col = 0; col < 3; ++col) {
			SDL2pp::Rect from(src_x[col], src_y[row],
					  src_x[col + 1] - src_x[col],
					  src_y[row + 1] - src_y[row]);
			SDL2pp::Rect to(dst_x[col], dst_y[row],
					dst_x[col + 1] - dst_x[col],
					dst_y[row + 1] - dst_y[row]);
			if (to.w <= 0 || to.h <= 0)
				continue;
			renderer.Copy(frame.texture.get(), from, to);
		}
	}
}
