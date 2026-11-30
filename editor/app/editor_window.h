#ifndef EDITOR_WINDOW_H_
#define EDITOR_WINDOW_H_

#include <QMainWindow>
#include <QString>
#include <QWidget>
#include "assets_manager.h"
#include "editor_actions.h"
#include "map_provider.h"
#include "map_resize_controller.h"
#include "map_view.h"
#include "options_panel.h"
#include "sprite_sheet.h"
#include "world.h"
#include "world_file_controller.h"
#include "resize_bar.h"
#include "zone_selector.h"
#include "zoom_bar.h"

#define WIDTH_EDITOR_WINDOW 1000
#define HEIGHT_EDITOR_WINDOW 600

class QHBoxLayout;

/*
 * Coordina los componentes del editor de mapas.
 */
class EditorWindow : public QMainWindow {
	Q_OBJECT

    private:
	World world;
	AssetsManager assets_manager;
	SpriteSheet sheet;
	MapProvider map_provider;

	OptionsPanel *opt_panel = nullptr;
	MapView *map_view = nullptr;
	ZoneSelector *zone_selector = nullptr;
	ZoomBar *zoom_bar = nullptr;
	ResizeBar *resize_bar = nullptr;
	EditorActions *actions = nullptr;
	WorldFileController *file_controller = nullptr;
	MapResizeController *resize_controller = nullptr;

	/*
	 * Crea el panel de opciones a la izquierda del contenido.
	 */
	void create_options_area(QWidget *parent, QHBoxLayout *content);

	/*
	 * Crea el visor del mapa con sus barras de herramientas.
	 */
	QWidget *create_map_area(QWidget *parent, QHBoxLayout *content);

	/*
	 * Conecta las señales de la paleta de assets.
	 */
	void connect_options_signals();

	/*
	 * Conecta las señales del selector de zonas.
	 */
	void connect_zone_signals();

	/*
	 * Arma el panel central y conecta los componentes de la interfaz.
	 */
	void create_central_panel();

	/*
	 * Muestra el mapa de la zona elegida y actualiza la paleta.
	 */
	void change_zone(MapType type);

	/*
	 * Muestra las categorías disponibles para la zona indicada.
	 */
	void update_options(MapType type);

    private slots:
	/*
	 * Limpia el historial y muestra el mundo recién cargado.
	 */
	void on_world_loaded();

	/*
	 * Aplica el nuevo tamaño pedido al mapa actual.
	 */
	void on_resize_requested(int width, int height);

	/*
	 * Muestra los assets de la categoría elegida.
	 */
	void on_category_selected(const QString &category);

	/*
	 * Vuelve a mostrar las categorías de la zona actual.
	 */
	void on_back_to_categories();

	/*
	 * Muestra el nivel de caverna elegido.
	 */
	void on_cavern_level_changed(int level);

    public:
	/*
	 * Crea la ventana, precarga los sprites y conecta las señales.
	 */
	explicit EditorWindow(QWidget *parent = nullptr);
};

#endif // EDITOR_WINDOW_H_
