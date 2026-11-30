#ifndef EDITOR_MAP_RESIZE_CONTROLLER_H_
#define EDITOR_MAP_RESIZE_CONTROLLER_H_

#include <QObject>
#include "map.h"

/*
 * Ajusta las dimensiones del mapa sin pedir confirmaciones.
 */
class MapResizeController : public QObject {
	Q_OBJECT

    public:
	/*
	 * Crea el controlador.
	 */
	explicit MapResizeController(QObject *parent = nullptr);

	/*
	 * Lleva el mapa al ancho y alto pedidos, respetando los límites.
	 * Devuelve true si las dimensiones cambiaron.
	 */
	bool resize(Map &map, int width, int height);
};

#endif // EDITOR_MAP_RESIZE_CONTROLLER_H_
