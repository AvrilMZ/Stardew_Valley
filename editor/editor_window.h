#ifndef EDITOR_WINDOW_H_
#define EDITOR_WINDOW_H_
#include <QMainWindow>
#include <QLabel>
#include <QWidget>
#include <QButtonGroup>
#include <QComboBox>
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
	MapView *mapView = nullptr;
	QComboBox *zoneSelector = nullptr;
	QWidget *optPanel = nullptr;
	QButtonGroup *groundButtons = nullptr;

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
    * Cambiamos la zona por otra seleccionada
    */
	void changeZone(MapType type);

	/*
    * Creamos el panel central del editor
    */
	void createCentralPanel();

	/*
    * Creamos la paleta de opciones dependiendo lo seleccionado
    */
	void createOptions();

	/*
    * Creamos el mapa pedido
    */
	void createMap();

    public:
	/*
    * Creamos el menu del editor de mapas
    */
	explicit EditorWindow(const std::string &nameWorld,
			      QWidget *parent = nullptr);
};

#endif //EDITOR_WINDOW_H_