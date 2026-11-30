#ifndef EDITOR_ZOOM_BAR_H_
#define EDITOR_ZOOM_BAR_H_

#include <QLabel>
#include <QWidget>

/*
 * Controles de zoom del mapa. Dueño del valor de zoom.
 */
class ZoomBar : public QWidget {
	Q_OBJECT

    private:
	QLabel *label = nullptr;
	double zoom = 1.0;

	/*
	 * Actualiza el texto del porcentaje de zoom.
	 */
	void update_label();

    public:
	/*
	 * Crea los botones de acercar, alejar y restablecer.
	 */
	explicit ZoomBar(QWidget *parent = nullptr);

    public slots:
	/*
	 * Fija el zoom (entre 0.5 y 3.0) y notifica el cambio.
	 */
	void set_zoom(double value);

	/*
	 * Aumenta el zoom en 0.25.
	 */
	void zoom_in();

	/*
	 * Disminuye el zoom en 0.25.
	 */
	void zoom_out();

	/*
	 * Vuelve al zoom del 100%.
	 */
	void reset_zoom();

    signals:
	/*
	 * Se emite con cada nuevo valor de zoom.
	 */
	void zoom_changed(double value);
};

#endif // EDITOR_ZOOM_BAR_H_
