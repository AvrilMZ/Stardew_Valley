#ifndef EDITOR_OPTIONS_PANEL_H_
#define EDITOR_OPTIONS_PANEL_H_

#include <QWidget>
#include <QStringList>
#include <QPixmap>
#include <QLayout>
#include <QVBoxLayout>
#include <vector>
#include "map.h"
#include "sprite_sheet.h"

#define BUTTON_SIZE_ICON 48
#define MIN_WIDTH 180
#define MIN_HEIGHT 90

class OptionsPanel : public QWidget {
	Q_OBJECT

    private:
	SpriteSheet &sheet;
	QVBoxLayout *optionsLayout = nullptr;

	/*
    * Agregamos un tile a la paleta de opciones
    */
	void addTileOption(const TileOption &option);

    public:
	/*
    * Creamos el panel de las opciones dependiendo de la zona
    */
	explicit OptionsPanel(SpriteSheet &sheet, QWidget *parent = nullptr);

	/*
	* Mostramos las opciones dadas
	*/
	void showTileOptions(const std::vector<TileOption> &options);

	/*
    * Mostramos las diferentes opciones
    */
	void showCategories(const QStringList &categories);

	/*
    * Mostramos las opciones de la categoria pedida
    */
	void showCategoryOptions(MapType type, const QString &category);

	/*
    * Borramos la paleta de opciones 
    */
	void clear();

    signals:
	void tileSelected(const Tile &tile, EntityType type,
			  PortalType portalType);
	void npcSelected(const Tile &tile, NPCName name);
	void categorySelected(const QString &category);
	void backToCategories();
};

#endif // EDITOR_OPTIONS_PANEL_H_
