#ifndef EDITOR_STYLE_H_
#define EDITOR_STYLE_H_

#include <QString>

class QApplication;

/*
 * Define la apariencia general del editor.
 */
class EditorStyle {
    private:
	/*
	 * Devuelve la hoja de estilos compartida por todos los widgets.
	 */
	static QString stylesheet();

	/*
	 * Estilo base de los widgets.
	 */
	static QString widget_styles();

	/*
	 * Estilo de la barra de herramientas.
	 */
	static QString toolbar_styles();

	/*
	 * Estilo de la barra de menú y sus desplegables.
	 */
	static QString menu_styles();

	/*
	 * Estilo de los botones.
	 */
	static QString button_styles();

	/*
	 * Estilo de combos y campos numéricos.
	 */
	static QString input_styles();

	/*
	 * Estilo de las etiquetas.
	 */
	static QString label_styles();

	/*
	 * Estilo de las áreas y barras de desplazamiento.
	 */
	static QString scroll_styles();

    public:
	/*
	 * Aplica el tema visual a la aplicación.
	 */
	static void apply(QApplication &app);
};

#endif // EDITOR_STYLE_H_
