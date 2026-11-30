#ifndef EDITOR_ASSET_BUTTON_H_
#define EDITOR_ASSET_BUTTON_H_

#include <QToolButton>
#include "sprite_sheet.h"

#define BUTTON_SIZE_ICON 48
#define MIN_WIDTH 180
#define MIN_HEIGHT 90

/*
 * Botón de la paleta que representa un asset.
 */
class AssetButton : public QToolButton {
	Q_OBJECT

    private:
	TileOption option;

    public:
	/*
	 * Crea el botón con el ícono y el nombre del asset.
	 */
	AssetButton(const TileOption &option, SpriteSheet &sheet,
		    QWidget *parent = nullptr);

	/*
	 * Devuelve el asset representado por el botón.
	 */
	const TileOption &get_option() const;
};

#endif // EDITOR_ASSET_BUTTON_H_
