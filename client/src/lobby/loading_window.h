#ifndef __LOADING_WINDOW_H__
#define __LOADING_WINDOW_H__

#include <QSplashScreen>
#include <QSize>
#include <QElapsedTimer>

class LoadingWindow {
    private:
	QElapsedTimer visibleTimer;
	QSplashScreen splash;

    public:
	/*
    * Crea la pantalla de carga
    */
	explicit LoadingWindow(const QSize &size);

	/*
    * Muestra la pantalla de carga
    */
	void show();

	/*
    * Cierra la pantalla de carga
    */
	void close();
};

#endif // __LOADING_WINDOW_H__
