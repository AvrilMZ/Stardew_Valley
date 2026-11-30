#ifndef EDITOR_MAP_HISTORY_H_
#define EDITOR_MAP_HISTORY_H_

#include <QObject>
#include <map>
#include <vector>
#include "map.h"

#define MAX_UNDO_STEPS 40

/*
 * Guarda copias de los mapas para poder deshacer cambios.
 * Cada mapa tiene su propio historial, identificado por su dirección.
 */
class MapHistory : public QObject {
	Q_OBJECT

    private:
	std::map<Map *, std::vector<Map> > histories;

    public:
	/*
	 * Crea un historial vacío.
	 */
	explicit MapHistory(QObject *parent = nullptr);

	/*
	 * Guarda el estado actual del mapa antes de una edición.
	 */
	void push(Map &map);

	/*
	 * Restaura el último estado guardado del mapa.
	 */
	void undo(Map &map);

	/*
	 * Borra todo el historial, por ejemplo al cargar otro mundo.
	 */
	void clear();

	/*
	 * Indica si el mapa tiene cambios que se puedan deshacer.
	 */
	bool can_undo(Map &map) const;

    signals:
	/*
	 * Notifica si queda o no algo por deshacer.
	 */
	void undo_availability_changed(bool can_undo);
};

#endif // EDITOR_MAP_HISTORY_H_
