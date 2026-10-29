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
#include <QVBoxLayout>
#include <QComboBox>
#include <QStringList>
#include <QLayoutItem>
#include <QIcon>
#include <QSize>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QInputDialog>

EditorWindow::EditorWindow(const std::string &nameWorld, QWidget *parent)
	: QMainWindow(parent)
	, world(nameWorld)
	, assetsManager()
	, currentType(MapType::Farm)
{
	setWindowTitle("Stardew Valley - Editor de mapas");
	resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
	topBar();
	toolsBar();
	createCentralPanel();
	statusBar()->showMessage("Editor listo");
}

void EditorWindow::openWorld()
{
	QString path = QFileDialog::getOpenFileName(
		this, "Abrir mundo", QString(), "Archivos TOML (*.toml)");
	if (path.isEmpty()) {
		return;
	}
	try {
		World loadedWorld = WorldSerializer::load(path.toStdString());
		world.swap(loadedWorld);
		changeZone(currentType);
		setWindowTitle(
			QString("Stardew Valley - Editor de mapas - %1")
				.arg(QString::fromStdString(world.getName())));
		statusBar()->showMessage("Mundo cargado correctamente");
		QMessageBox::information(this, "Mundo cargado",
					 "El mundo se cargó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(this, "Error al abrir el mundo",
				      QString::fromUtf8(error.what()));
	}
	return;
}

void EditorWindow::saveWorld()
{
	QString path = QFileDialog::getSaveFileName(
		this, "Guardar mundo",
		QString::fromStdString(world.getName()) + ".toml",
		"Archivos TOML (*.toml)");
	if (path.isEmpty()) {
		return;
	}
	if (!path.endsWith(".toml", Qt::CaseInsensitive)) {
		path += ".toml";
	}
	try {
		WorldSerializer::save(world, path.toStdString());
		QMessageBox::information(this, "Mundo guardado",
					 "El mundo se guardó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(this, "Error al guardar",
				      QString::fromUtf8(error.what()));
	}
	return;
}

void EditorWindow::topBar()
{
	QMenu *menuArchivo = menuBar()->addMenu("Archivo");
	QAction *accionAbrir = menuArchivo->addAction("Abrir mapa");
	QAction *accionGuardar = menuArchivo->addAction("Guardar mapa");
	menuArchivo->addSeparator();
	QAction *accionSalir = menuArchivo->addAction("Salir");
	connect(accionAbrir, &QAction::triggered, this,
		&EditorWindow::openWorld);
	connect(accionGuardar, &QAction::triggered, this,
		&EditorWindow::saveWorld);
	connect(accionSalir, &QAction::triggered, this, &QWidget::close);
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
	currentType = type;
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
	updateOptions(type);
	statusBar()->showMessage("Zona cambiada");
}

QStringList EditorWindow::getCategories(MapType type)
{
	switch (type) {
	case MapType::Farm:
		return { "Terreno", "Objetos", "Decoración", "Estructuras" };
	case MapType::HomeInterior:
		return { "Pisos y paredes", "Objetos", "Decoración" };
	case MapType::Town:
		return { "Terreno", "Estructuras", "NPCs", "Decoración" };
	case MapType::Cavern:
		return { "Pisos y paredes", "Minerales", "Trampas", "Objetos",
			 "Entradas y salidas" };
	}
	return {};
}

void EditorWindow::updateOptions(MapType type)
{
	optPanel->showCategories(getCategories(type));
}

void EditorWindow::createCentralPanel()
{
	QWidget *central = new QWidget(this);
	auto *mainLayout = new QVBoxLayout(central);
	createZoneSelector();
	mainLayout->addWidget(zoneSelector);
	auto *contentLayout = new QHBoxLayout();

	auto *optionsScroll = new QScrollArea(central);
	optionsScroll->setFixedWidth(240);
	optionsScroll->setWidgetResizable(true);
	optionsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	optPanel = new OptionsPanel(assetsManager, optionsScroll);
	optionsScroll->setWidget(optPanel);
	contentLayout->addWidget(optionsScroll);

	mapView = new MapView(&world.getFarm(), assetsManager);
	connect(optPanel, &OptionsPanel::tileSelected, mapView,
		&MapView::setSelectedTile);
	connect(optPanel, &OptionsPanel::spriteAdded, mapView,
		&MapView::addSprite);
	connect(optPanel, &OptionsPanel::categorySelected, this,
		[this](const QString &category) {
			optPanel->showCategoryOptions(currentType, category);
		});
	auto *scrollArea = new QScrollArea(central);
	scrollArea->setWidget(mapView);
	scrollArea->setWidgetResizable(false);
	scrollArea->setAlignment(Qt::AlignCenter);
	contentLayout->addWidget(scrollArea, 1);
	mainLayout->addLayout(contentLayout);
	setCentralWidget(central);
	updateOptions(currentType);
}
