# ifndef EDITOR_OPTIONS_PANEL_H_
# define EDITOR_OPTIONS_PANEL_H_

#include <QWidget>
#include <QStringList>
#include <QPixmap>
#include <QLayout>
#include <QVBoxLayout>
#include "map.h"
#include "assets_manager.h"


class OptionsPanel : public QWidget{
    Q_OBJECT

private:
    AssetsManager &assetsManager;
    QVBoxLayout *optionsLayout = nullptr;

	/*
    * Creamos un tile
    */
	void createTile(const QString &name, const QPixmap &tileset, TilesetType tilesetType, GroundType groundType, int x, int y, int width, int height);

    /*
    * Agregamos un tile a la paleta de opciones
    */
    void addTileOption(const QString &name, const QPixmap &sprite, const Tile &tile);

	/*
    * Mostramos las distintas paletas de la granja
    */
	void showFarmGroundOptions();
	void showFarmObjectOptions();
	void showFarmDecorationOptions();
	void showFarmStructsOptions();

	/*
    * Mostramos las distintas paletas del interior de la cabaña
    */
	void showHouseInteriorFloorAndWallOptions();
	void showHouseInteriorObjectOptions();
	void showHouseInteriorDecorationOptions();

	/*
    * Mostramos las paletas del pueblo
    */
	void showTownGroundOptions();
	void showTownObjectOptions();
	void showTownDecorationOptions();
	void showTownStructsOptions();

	/*
    * Mostramos las paletas de la caverna del nivel dado
    */
	void showCavernFloorAndWallOptions(int level);
	void showCavernOreOptions(int level);
	void showCavernTrapOptions(int level);
	void showCavernEntranceAndExitOptions();
    
signals:
    void tileSelected(const Tile &tile);
    void spriteAdded(const Tile &tile, const QPixmap &sprite);
    void categorySelected(const QString &category);

public:
    /*
    * Creamos el panel de las opciones dependiendo de la zona
    */
    explicit OptionsPanel(AssetsManager &assetsManager, QWidget *parent = nullptr);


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

};

#endif // EDITOR_OPTIONS_PANEL_H_
