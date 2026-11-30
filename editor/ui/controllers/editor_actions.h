#ifndef EDITOR_ACTIONS_H_
#define EDITOR_ACTIONS_H_

#include <QAction>
#include <QObject>

class QMainWindow;

/*
 * Crea y expone las acciones de la barra de herramientas del editor.
 */
class EditorActions : public QObject {
	Q_OBJECT

    private:
	QAction *undo_action = nullptr;

    public:
	/*
	 * Construye las acciones en la ventana indicada.
	 */
	explicit EditorActions(QMainWindow *window, QObject *parent = nullptr);

	/*
	 * Devuelve la acción de deshacer, para habilitarla o deshabilitarla.
	 */
	QAction *get_undo_action() const;

    signals:
	/*
	 * Se emite al pedir salir del editor.
	 */
	void exit_requested();

	/*
	 * Se emite al pedir abrir un mundo.
	 */
	void open_requested();

	/*
	 * Se emite al pedir guardar el mundo.
	 */
	void save_requested();

	/*
	 * Se emite al pedir deshacer (Ctrl+Z).
	 */
	void undo_requested();

	/*
	 * Se emite al activar o desactivar el modo borrar.
	 */
	void erase_mode_toggled(bool enabled);
};

#endif // EDITOR_ACTIONS_H_
