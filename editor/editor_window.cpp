#include "editor_window.h"
#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QComboBox>
#include <QStringList>
#include <QFileDialog>
#include <QMessageBox>
#include <QActionGroup>
#include <QLabel>
#include <QPushButton>

EditorWindow::EditorWindow(const std::string &nameWorld, QWidget *parent)
	: QMainWindow(parent)
	, world(nameWorld)
	, assetsManager()
	, sheet(assetsManager)
	, currentType(MapType::Farm)
{
	sheet.preloadSprites();
	setWindowTitle("Stardew Valley - Editor de mapas");
	resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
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
		World loadedWorld = WorldSerializer::load(sheet, path.toStdString());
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

void EditorWindow::toolsBar()
{
	QToolBar *herramientas = addToolBar("Herramientas");
	herramientas->setMovable(false);
	herramientas->setIconSize(QSize(20, 20));
	QAction *accionSalir = herramientas->addAction("Salir");
	QAction *accionAbrir = herramientas->addAction("Abrir mapa");
	QAction *accionGuardar = herramientas->addAction("Guardar mapa");
	herramientas->addSeparator();

	connect(accionSalir, &QAction::triggered, this, &QWidget::close);
	connect(accionAbrir, &QAction::triggered, this,
		&EditorWindow::openWorld);
	connect(accionGuardar, &QAction::triggered, this,
		&EditorWindow::saveWorld);

	QAction *select = herramientas->addAction("Seleccionar");
	eraseAction = herramientas->addAction("Borrar");

	select->setCheckable(true);
	eraseAction->setCheckable(true);

	auto *group = new QActionGroup(this);
	group->setExclusive(true);
	group->addAction(select);
	group->addAction(eraseAction);
	select->setChecked(true);
	herramientas->addSeparator();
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

void EditorWindow::createZoom(QWidget *mapContainer, QVBoxLayout *mapLayout)
{
	auto *zoomLayout = new QHBoxLayout();
	auto *zoomOutButton = new QPushButton("-", mapContainer);
	auto *zoomInButton = new QPushButton("+", mapContainer);
	auto *resetZoomButton = new QPushButton("Restablecer", mapContainer);

	zoomLabel = new QLabel("100%", mapContainer);
	zoomOutButton->setFixedSize(32, 30);
	zoomInButton->setFixedSize(32, 30);
	zoomLayout->addStretch();
	zoomLayout->addWidget(zoomOutButton);
	zoomLayout->addWidget(zoomLabel);
	zoomLayout->addWidget(zoomInButton);
	zoomLayout->addWidget(resetZoomButton);
	mapLayout->addLayout(zoomLayout);
	connect(zoomInButton, &QPushButton::clicked, this, [this]() {
		mapView->zoomIn();
		zoomLabel->setText(QString("%1%").arg(
			static_cast<int>(mapView->getZoom() * 100)));
	});
	connect(zoomOutButton, &QPushButton::clicked, this, [this]() {
		mapView->zoomOut();
		zoomLabel->setText(QString("%1%").arg(
			static_cast<int>(mapView->getZoom() * 100)));
	});
	connect(resetZoomButton, &QPushButton::clicked, this, [this]() {
		mapView->setZoom(1.0);
		zoomLabel->setText("100%");
	});
}

void EditorWindow::changeZone(MapType type)
{
	currentType = type;
	switch (type) {
	case MapType::Farm:
		mapView->setMap(world.getFarm());
		break;
	case MapType::HomeInterior:
		mapView->setMap(world.getHomeInteriorTemplate());
		break;
	case MapType::Town:
		mapView->setMap(world.getTown());
		break;
	case MapType::Cavern:
		// después ver que nivel seleccionar
		mapView->setMap(world.getCavernLevel(1));
		break;
	}
	double initialZoom = 1.0;
	if (type == MapType::HomeInterior) {
		initialZoom = 1.5;
	}
	mapView->setZoom(initialZoom);
	zoomLabel->setText(
		QString("%1%").arg(static_cast<int>(initialZoom * 100)));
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
	optPanel = new OptionsPanel(sheet, optionsScroll);
	optionsScroll->setWidget(optPanel);
	contentLayout->addWidget(optionsScroll);

	mapView = new MapView(&world.getFarm(), sheet);
	connect(optPanel, &OptionsPanel::tileSelected, mapView,
		&MapView::setSelectedTile);
	connect(optPanel, &OptionsPanel::npcSelected, mapView,
		&MapView::setSelectedNPC);
	connect(optPanel, &OptionsPanel::categorySelected, this,
		[this](const QString &category) {
			optPanel->showCategoryOptions(currentType, category);
		});
	connect(optPanel, &OptionsPanel::backToCategories, this,
		[this]() { updateOptions(currentType); });
	connect(eraseAction, &QAction::toggled, mapView,
		&MapView::setEraseMode);
	auto *mapContainer = new QWidget(central);
	auto *mapLayout = new QVBoxLayout(mapContainer);

	mapLayout->setContentsMargins(0, 0, 0, 0);
	mapLayout->setSpacing(6);

	createZoom(mapContainer, mapLayout);

	auto *scrollArea = new QScrollArea(mapContainer);
	scrollArea->setWidget(mapView);
	scrollArea->setAlignment(Qt::AlignCenter);
	scrollArea->setWidgetResizable(false);
	mapLayout->addWidget(scrollArea, 1);
	contentLayout->addWidget(mapContainer, 1);

	mainLayout->addLayout(contentLayout);
	setCentralWidget(central);
	updateOptions(currentType);
}
