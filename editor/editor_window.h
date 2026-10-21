#ifndef EDITOR_WINDOW_H_
#define EDITOR_WINDOW_H_
#include <QMainWindow>
#include <QWidget>
#include <QComboBox>
#include <QStringList>
#include <QPixmap>
#include <string>
#include "world.h"
#include "map.h"
#include "map_view.h"
#include "assets_manager.h"

#define WIDTH_EDITOR_WINDOW 1000
#define HEIGHT_EDITOR_WINDOW 600

class EditorWindow : public QMainWindow {
	Q_OBJECT
    private:
	World world;
	AssetsManager assetsManager;
	MapType currentType;
	MapView *mapView = nullptr;
	QComboBox *zoneSelector = nullptr;
	QWidget *optPanel = nullptr;

	/*
    * Creamos la barra de menu
    */
	void topBar();

	/*
    * Creamos la barra de herramientas
    */
	void toolsBar();

	/*
    * Creamos la selección de las zonas del mundo
    */
	void createZoneSelector();

	/*
    * Creamos el panel central del editor
    */
	void createCentralPanel();

	/*
    * Cambiamos la zona por otra seleccionada
    */
	void changeZone(MapType type);

	/*
    * Obtenemos las distintas categorias segun la zona
    */
	QStringList getCategories(MapType type);

	/*
    * Actualizamos la paleta de opciones por el cambio de zona
    */
	void updateOptions(MapType type);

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

	/*
    * Mostramos las diferentes opciones
    */
	void showCategoryOptions(const QString &category);

	/*
    * Borramos la paleta de opciones 
    */
	void clearOptions();

	/*
    * Creamos un tile
    */
	void createTile(const QString &type, const QPixmap &tileset,
			TilesetType tilesetType, GroundType groundType, int x,
			int y, int width, int height);

	/*
    * Agregamos un tile a la paleta de opciones
    */
	void addTileOption(const QString &name, const QPixmap &sprite,
			   const Tile &tile);

	/*
    * Creamos el mundo pedido
    */
	void createWorld();

	/*
    * Guardarmos el mundo editado
    */
	void saveWorld();

	/*
    * Abrimos el mundo dado
    */
	void openWorld();

    public:
	/*
    * Creamos el menu del editor de mapas
    */
	explicit EditorWindow(const std::string &nameWorld,
			      QWidget *parent = nullptr);
};

#endif //EDITOR_WINDOW_H_
