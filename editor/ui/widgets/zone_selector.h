#ifndef EDITOR_ZONE_SELECTOR_H_
#define EDITOR_ZONE_SELECTOR_H_

#include <QComboBox>
#include <QWidget>
#include "utils.h"

/*
 * Selector de zona del mundo y de nivel de caverna.
 */
class ZoneSelector : public QWidget {
	Q_OBJECT

    private:
	QComboBox *zones = nullptr;
	QComboBox *cavern_levels = nullptr;

    private slots:
	/*
	 * Avisa de la zona elegida en el selector.
	 */
	void on_zone_changed(int index);

	/*
	 * Avisa del nivel de caverna elegido.
	 */
	void on_cavern_level_changed(int index);

    public:
	/*
	 * Crea ambos selectores y conecta sus cambios.
	 */
	explicit ZoneSelector(QWidget *parent = nullptr);

	/*
	 * Muestra u oculta el selector de niveles de caverna.
	 */
	void set_cavern_level_visible(bool visible);

    signals:
	/*
	 * Se emite al elegir una zona del mundo.
	 */
	void zone_changed(MapType type);

	/*
	 * Se emite al elegir un nivel de caverna (1 a 10).
	 */
	void cavern_level_changed(int level);
};

#endif // EDITOR_ZONE_SELECTOR_H_
