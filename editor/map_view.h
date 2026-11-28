#ifndef EDITOR_MAP_VIEW_H_
#define EDITOR_MAP_VIEW_H_

#include <QWidget>
#include "map.h"
#include "sprite_sheet.h"
#include <QString>
#include <QRect>
#include <QMouseEvent>
#include <map>
#include <tuple>
#include <QPixmap>

class MapView : public QWidget {
	Q_OBJECT
    private:
	Map *map;
	SpriteSheet &sheet;
	Tile selectedTile;
	EntityType selectedEntityType = EntityType::Generic;
	NPCName selectedNPC = NPCName::NONE;
	PortalType selectedPortalType = PortalType::NONE;
	double zoom = 1.0;
	bool eraseMode = false;

	/*
    * Actualizamos el tamaño del mapa
    */
	void updateMapSize();

	/*
	* Registra un portal en el mapa
	*/
	void configureSelectedPortal(int x, int y);

	/*
	* Modo borrado: elimina lo seleccionado
	*/
	void eraseAt(int x, int y);

	/*
	* Modo pintado: pinta lo seleccionado
	*/
	void paintAt(int x, int y);

    protected:
	/*
    * Dibujamos el mapa en pantalla
    */
	void paintEvent(QPaintEvent *event) override;

	/*
    * Pintamos el tile donde se hizo click por la opción dada
    */
	void mousePressEvent(QMouseEvent *event) override;

    public:
	/*
    * Creamos el mapa que se muestra en pantalla
    */
	explicit MapView(Map *map, SpriteSheet &sheet);

	/*
    * Seteamos un nuevo mapa
    */
	void setMap(Map &newMap);

	/*
    * Cambia el tile que se colocará al hacer click
    */
	void setSelectedTile(const Tile &tile, EntityType type,
			     PortalType portalType);

	/*
	* Cambia el NPC que se colocará al hacer click
	*/
	void setSelectedNPC(const Tile &tile, NPCName name);

	/*
    * Actualiza la representación visual del mapa.
    */
	void refresh();

	/*
	* Setea el modo de borrar
	*/
	void setEraseMode(bool enabled);

	/*
	* Setea el zoom
	*/
	void setZoom(double value);

	/*
	* Se hace un acercamiento del mapa con el zoom
	*/
	void zoomIn();

	/*
	* Se hace un alejamiento del mapa con el zoom
	*/
	void zoomOut();

	/*
	* Obtiene el zoom actual
	*/
	double getZoom() const;
};

#endif // EDITOR_MAP_VIEW_H_
