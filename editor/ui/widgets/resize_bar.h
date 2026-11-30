#ifndef EDITOR_RESIZE_BAR_H_
#define EDITOR_RESIZE_BAR_H_

#include <QSpinBox>
#include <QWidget>

/*
 * Define el tamaño del mapa y permite vaciarlo por completo.
 */
class ResizeBar : public QWidget {
	Q_OBJECT

    private:
	QSpinBox *rows = nullptr;
	QSpinBox *columns = nullptr;

    private slots:
	/*
	 * Pide el tamaño indicado en los campos.
	 */
	void on_apply_clicked();

    public:
	/*
	 * Crea los campos de filas y columnas, aplicar y borrar todo.
	 */
	explicit ResizeBar(QWidget *parent = nullptr);

    public slots:
	/*
	 * Muestra las dimensiones actuales del mapa en los campos.
	 */
	void set_size(int width, int height);

    signals:
	/*
	 * Pide ajustar el mapa a las dimensiones indicadas.
	 */
	void resize_requested(int width, int height);

	/*
	 * Pide vaciar por completo el mapa actual.
	 */
	void clear_requested();
};

#endif // EDITOR_RESIZE_BAR_H_
