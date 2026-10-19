#include "editor_window.h"
#include "asset_path.h"
#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QComboBox>

EditorWindow::EditorWindow(const std::string &nameWorld, QWidget *parent)
	: QMainWindow(parent)
	, world(nameWorld)
	, assetsManager()
{
	setWindowTitle("Stardew Valley - Editor de mapas");
	resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
	topBar();
	toolsBar();
	createCentralPanel();
	statusBar()->showMessage("Editor listo");
}

void EditorWindow::createMap()
{
	return;
}

void EditorWindow::topBar()
{
	QMenu *menuArchivo = menuBar()->addMenu("Archivo");
	menuArchivo->addAction("Abrir mapa");
	menuArchivo->addAction("Guardar mapa");
	menuArchivo->addSeparator();
	menuArchivo->addAction("Salir");
	menuArchivo->addSeparator();
	QAction *accionCrear = menuArchivo->addAction("Crear mapa");
	QAction *accionSalir = menuArchivo->addAction("Salir");
	connect(accionCrear, &QAction::triggered, this,
		&EditorWindow::createMap);
	connect(accionSalir, &QAction::triggered, this, &QWidget::close);
	// mas adelante completar esto
}

void EditorWindow::toolsBar()
{
	QToolBar *herramientas = addToolBar("Herramientas");
	herramientas->addAction("Seleccionar");
	herramientas->addAction("Terreno");
	herramientas->addAction("Objetos");
}

void EditorWindow::createZoneSelector()
{
	zoneSelector = new QComboBox(this);
	zoneSelector->addItem("Granja");
	zoneSelector->addItem("Interior de la cabaña");
	zoneSelector->addItem("Pueblo");
	zoneSelector->addItem("Caverna");
	connect(zoneSelector, &QComboBox::currentIndexChanged, this,
		[this](int index) { changeZone(static_cast<MapType>(index)); });
}

void EditorWindow::changeZone(MapType type)
{
	switch (type) {
	case MapType::Farm:
		mapView->setMap(world.getFarm());
		break;
	case MapType::HomeInterior:
		mapView->setMap(world.getHomeInterior());
		break;
	case MapType::Town:
		mapView->setMap(world.getTown());
		break;
	case MapType::Cavern:
		// después ver que nivel seleccionar
		mapView->setMap(world.getCavernLevel(1));
		break;
	}
	mapView->refresh();
}

void EditorWindow::createOptions()
{
	auto *layout = qobject_cast<QVBoxLayout *>(optPanel->layout());
	if (!layout) {
		layout = new QVBoxLayout(optPanel);
	}
	auto *title = new QLabel("Pisos naturales", optPanel);
	layout->addWidget(title);
	const QList<QPair<QString, GroundType> > grounds = {
		{ "Suelo", GroundType::Ground },
		{ "Hierba", GroundType::Grass },
		{ "Camino", GroundType::Road },
		{ "Agua", GroundType::Water }
	};
	for (const auto &entry : grounds) {
		auto *button = new QPushButton(entry.first, optPanel);
		button->setCheckable(true);
		groundButtons->addButton(button);
		layout->addWidget(button);
		connect(button, &QPushButton::clicked, this,
			[this, type = entry.second]() {
				Tile tile;
				tile.ground = type;
				mapView->setSelectedTile(tile);
				statusBar()->showMessage(
					"Terreno seleccionado");
			});
	}
	layout->addStretch();
}

void EditorWindow::createCentralPanel()
{
	QWidget *central = new QWidget(this);
	auto *mainLayout = new QVBoxLayout(central);
	createZoneSelector();
	mainLayout->addWidget(zoneSelector);
	auto *contentLayout = new QHBoxLayout();
	optPanel = new QWidget(central);
	optPanel->setFixedWidth(220);
	auto *optLayout = new QVBoxLayout(optPanel);
	optLayout->addWidget(new QLabel("Opciones de terreno", optPanel));
	groundButtons = new QButtonGroup(this);
	groundButtons->setExclusive(true);
	createOptions();
	contentLayout->addWidget(optPanel);
	mapView = new MapView(&world.getFarm(), assetsManager);
	auto *scrollArea = new QScrollArea(central);
	scrollArea->setWidget(mapView);
	scrollArea->setWidgetResizable(false);
	scrollArea->setAlignment(Qt::AlignCenter);
	contentLayout->addWidget(scrollArea, 1);
	mainLayout->addLayout(contentLayout);
	setCentralWidget(central);
}
