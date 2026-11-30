#ifndef EDITOR_OPTIONS_PANEL_H_
#define EDITOR_OPTIONS_PANEL_H_

#include <QAbstractButton>
#include <QButtonGroup>
#include <QVBoxLayout>
#include <QString>
#include <vector>
#include "selected_asset_panel.h"
#include "sprite_sheet.h"

/*
 * Paleta lateral de assets organizada por categorías.
 */
class OptionsPanel : public QWidget {
	Q_OBJECT

    private:
	SpriteSheet &sheet;
	QButtonGroup *buttons = nullptr;
	SelectedAssetPanel *selection = nullptr;
	QVBoxLayout *options = nullptr;
	QString selected;

	/*
	 * Crea un botón para una opción y conecta su selección.
	 */
	void add_tile_option(const TileOption &option);

	/*
	 * Agrega un título destacado a la paleta.
	 */
	void add_title(const QString &text);

    private slots:
	/*
	 * Registra el asset del botón presionado y avisa de la selección.
	 */
	void on_asset_clicked(QAbstractButton *button);

	/*
	 * Avisa de la categoría del botón presionado.
	 */
	void on_category_clicked();

    public:
	/*
	 * Crea la paleta con el panel del asset seleccionado.
	 */
	explicit OptionsPanel(SpriteSheet &sheet, QWidget *parent = nullptr);

	/*
	 * Muestra los assets de una categoría con botón de volver.
	 */
	void show_tile_options(const std::vector<TileOption> &tiles);

	/*
	 * Muestra las categorías de la zona actual.
	 */
	void show_categories(const QStringList &categories);

	/*
	 * Muestra los assets de la categoría elegida dentro de una zona.
	 */
	void show_category_options(MapType zone, const QString &category);

	/*
	 * Elimina los botones de la paleta.
	 */
	void clear();

    signals:
	/*
	 * Se emite al elegir un tile normal.
	 */
	void tile_selected(const Tile &tile, EntityType type,
			  PortalType portal_type);

	/*
	 * Se emite al elegir un NPC.
	 */
	void npc_selected(const Tile &tile, NPCName name);

	/*
	 * Se emite al abrir una categoría.
	 */
	void category_selected(const QString &category);

	/*
	 * Se emite al presionar "Volver".
	 */
	void back_to_categories();
};

#endif // EDITOR_OPTIONS_PANEL_H_
