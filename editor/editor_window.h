#ifndef EDITOR_WINDOW_H
#define EDITOR_WINDOW_H
#include <QMainWindow>
#include <QLabel>

#define WIDTH_EDITOR_WINDOW 1000
#define HEIGHT_EDITOR_WINDOW 700

class EditorWindow : public QMainWindow {
    Q_OBJECT
private:
    QLabel* areaEdicion;

    /*
    * Creamos la barra de menu
    */
    void topBar();

    /*
    * Creamos la barra de herramientas
    */
    void toolsBar();

    /*
    * Creamos el mapa pedido
    */
    void createMap();

public:
    /*
    * Creamos el menu del editor de mapas
    */
    explicit EditorWindow(QWidget* parent = nullptr);

};

#endif