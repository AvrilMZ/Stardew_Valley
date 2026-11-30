#ifndef EDITOR_SELECTED_ASSET_PANEL_H_
#define EDITOR_SELECTED_ASSET_PANEL_H_

#include <QFrame>
#include <QLabel>
#include "asset_utils.h"
#include "sprite_sheet.h"

/*
 * Muestra el asset seleccionado actualmente.
 */
class SelectedAssetPanel : public QFrame {
	Q_OBJECT

    private:
	SpriteSheet &sheet;
	QLabel *icon = nullptr;
	QLabel *name = nullptr;

    public:
	/*
	 * Crea el panel vacío con el mensaje "ninguno".
	 */
	SelectedAssetPanel(SpriteSheet &sheet, QWidget *parent = nullptr);

	/*
	 * Muestra el ícono y el nombre del asset elegido.
	 */
	void show(const TileOption &option);
};

#endif // EDITOR_SELECTED_ASSET_PANEL_H_
