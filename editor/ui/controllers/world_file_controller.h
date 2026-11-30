#ifndef EDITOR_WORLD_FILE_CONTROLLER_H_
#define EDITOR_WORLD_FILE_CONTROLLER_H_

#include <QObject>
#include "sprite_sheet.h"
#include "world.h"

class QWidget;

/*
 * Maneja la apertura y el guardado de mundos en disco.
 */
class WorldFileController : public QObject {
	Q_OBJECT

    private:
	World &world;
	SpriteSheet &sheet;
	QWidget *parent_widget;

    public:
	/*
	 * Crea el controlador con el mundo y el catálogo de sprites.
	 */
	WorldFileController(World &world, SpriteSheet &sheet,
			    QWidget *parent_widget, QObject *parent = nullptr);

    public slots:
	/*
	 * Pide un archivo TOML, carga el mundo y avisa del cambio.
	 */
	void open();

	/*
	 * Pide nombre y destino, y guarda el mundo en un archivo TOML.
	 */
	void save();

    signals:
	/*
	 * Se emite cuando se cargó un mundo nuevo.
	 */
	void world_loaded();
};

#endif // EDITOR_WORLD_FILE_CONTROLLER_H_
