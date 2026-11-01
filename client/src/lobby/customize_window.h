#ifndef __CUSTOMIZE_WINDOW_H__
#define __CUSTOMIZE_WINDOW_H__

#include <QMainWindow>

class CustomizeWindow : public QWidget {
    private:
    public:
	/*
    * Crea la pantalla de costumización del personaje
    */
	CustomizeWindow();

	/*
    * Muestra la pantalla de la costumización
    */
	void show();
};

#endif // __CUSTOMIZE_WINDOW_H__
