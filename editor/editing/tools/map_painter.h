#ifndef EDITOR_MAP_PAINTER_H_
#define EDITOR_MAP_PAINTER_H_

#include <set>
#include <utility>
#include "brush.h"
#include "map.h"

/*
 * Aplica el pincel (o el borrador) sobre el mapa.
 * Mantiene el estado del trazo para no repetir celdas.
 */
class MapPainter {
    private:
	bool stroking = false;
	int last_x = -1;
	int last_y = -1;
	std::set<std::pair<int, int> > painted_cells;

	/*
	 * Pinta o borra una celda, con portal opcional.
	 */
	void paint_cell(Map &map, const Brush &brush, bool erase, int x, int y,
		       bool allow_portal);

	/*
	 * Pinta las celdas de una línea entre dos posiciones.
	 */
	void paint_line(Map &map, const Brush &brush, bool erase, int from_x,
		       int from_y, int to_x, int to_y);

	/*
	 * Configura el portal del pincel en la celda indicada.
	 */
	void configure_portal(Map &map, const Brush &brush, int x, int y);

    public:
	/*
	 * Comienza un trazo y pinta la celda inicial.
	 */
	void begin(Map &map, const Brush &brush, bool erase, int x, int y);

	/*
	 * Continúa el trazo hasta la celda indicada.
	 */
	void extend(Map &map, const Brush &brush, bool erase, int x, int y);

	/*
	 * Finaliza el trazo y libera el registro de celdas.
	 */
	void end();
};

#endif // EDITOR_MAP_PAINTER_H_
