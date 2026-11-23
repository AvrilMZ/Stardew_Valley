#ifndef EDITOR_WINDOW_H_
#define EDITOR_WINDOW_H_
#include <QMainWindow>
#include <QWidget>
#include <QComboBox>
#include <QStringList>
#include <QPixmap>
#include <string>
#include <QLabel>
#include "world.h"
#include "map.h"
#include "map_view.h"
#include "assets_manager.h"
#include "options_panel.h"
#include "world_serializer.h"
#include "sprite_sheet.h"

#define WIDTH_EDITOR_WINDOW 1000
#define HEIGHT_EDITOR_WINDOW 600

class EditorWindow : public QMainWindow {
	Q_OBJECT
    private:
	World world;
	AssetsManager assetsManager;
	SpriteSheet sheet;
	MapType currentType;
	OptionsPanel *optPanel;
	MapView *mapView = nullptr;
	QLabel *zoomLabel = nullptr;
	QAction *eraseAction = nullptr;
	QComboBox *zoneSelector = nullptr;
	QComboBox *cavernLevelSelector = nullptr;
	int currentCavernLevel = 1;

	/*
    * Creamos la barra de herramientas
    */
	void toolsBar();

	/*
    * Creamos la selección de las zonas del mundo
    */
	void createZoneSelector();

	/*
	* Creamos la selección de los niveles de las cavernas
	*/
	void createCavernSelector();

	/*
	* Creamos los botones de zoom y conectarlos con mapView
	*/
	void createZoom(QWidget *mapContainer, QVBoxLayout *mapLayout);

	/*
	* Actualiza el zoom visualmente
	*/
	void updateZoomLabel();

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
    * Guardarmos el mundo editado
    */
	void saveWorld();

	/*
    * Abrimos el mundo dado
    */
	void openWorld();

	/*
	* Obtenemos el mapa actual
	*/
	Map &currentMap();

	/*
	* Reajustamos el tamaño del mapa
	*/
	void resizeMap(bool row, bool atStart, bool add);

    public:
	/*
    * Creamos el menu del editor de mapas
    */
	explicit EditorWindow(QWidget *parent = nullptr);
};

#endif //EDITOR_WINDOW_H_
