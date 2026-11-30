#include "asset_button.h"
#include <QIcon>
#include <QSize>

AssetButton::AssetButton(const TileOption &option, SpriteSheet &sheet,
			 QWidget *parent)
	: QToolButton(parent)
	, option(option)
{
	const QPixmap *sprite = sheet.get_sprite(option.tile);
	setCheckable(true);
	setText(option.name);
	if (sprite != nullptr) {
		setIcon(QIcon(sprite->scaled(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON,
					     Qt::KeepAspectRatio,
					     Qt::FastTransformation)));
	}
	setIconSize(QSize(BUTTON_SIZE_ICON, BUTTON_SIZE_ICON));
	setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	setMinimumSize(MIN_WIDTH, MIN_HEIGHT);
	setToolTip(option.name);
	// clang-format off
	setStyleSheet(R"(
		QToolButton {
			background-color: #454545;
			color: #F2E8D5;
			border: 1px solid #66605A;
			border-radius: 6px;
			padding: 6px;
			margin: 3px;
			font-size: 11px;
		}
		QToolButton:hover { background-color: #5A5A52; }
		QToolButton:checked {
			background-color: #4E6E45;
			border: 2px solid #B7D79B;
			font-weight: bold;
		}
	)");
	// clang-format on
}

const TileOption &AssetButton::get_option() const
{
	return option;
}
