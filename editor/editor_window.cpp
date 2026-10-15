#include "editor_window.h"

#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>

void EditorWindow::createMap(){
    return;
}


void EditorWindow::topBar(){
    QMenu* menuArchivo = menuBar()->addMenu("Archivo");
    QAction* accionCrear = menuArchivo->addAction("Crear mapa");
    connect(accionCrear, &QAction::triggered, this, &EditorWindow::createMap);
    menuArchivo->addAction("Abrir mapa");
    menuArchivo->addAction("Guardar mapa");
    menuArchivo->addSeparator();
    menuArchivo->addAction("Salir");
}

void EditorWindow::toolsBar(){
    QToolBar* herramientas = addToolBar("Herramientas");
    herramientas->addAction("Seleccionar");
    herramientas->addAction("Terreno");
    herramientas->addAction("Objetos");
}

EditorWindow::EditorWindow(QWidget* parent): QMainWindow(parent) {
    setWindowTitle("Stardew Valley - Editor de mapas");
    resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
    topBar();
    toolsBar();
    QLabel* mensaje = new QLabel("Área de edición del mapa", this);
    mensaje->setAlignment(Qt::AlignCenter);
    setCentralWidget(mensaje);
    statusBar()->showMessage("Editor listo");
}

