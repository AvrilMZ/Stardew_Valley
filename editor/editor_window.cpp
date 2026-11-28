#include "editor_window.h"
#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QMenuBar>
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
#include <QInputDialog>
#include <QLineEdit>

EditorWindow::EditorWindow(QWidget *parent)
	: QMainWindow(parent)
	, world("Nuevo mundo")
	, assetsManager()
	, sheet(assetsManager)
	, currentType(MapType::Farm)
{
	sheet.preloadSprites();
	setWindowTitle("Stardew Valley - Editor de mapas");
	resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
	toolsBar();
	createCentralPanel();
}

void EditorWindow::openWorld()
{
	QString path = QFileDialog::getOpenFileName(
		this, "Abrir mundo", QString(), "Archivos TOML (*.toml)");
	if (path.isEmpty()) {
		return;
	}
	try {
		World loadedWorld =
			WorldSerializer::load(path.toStdString(), sheet);
		world.swap(loadedWorld);
		changeZone(currentType);
		QMessageBox::information(this, "Mundo cargado",
					 "El mundo se cargó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(this, "Error al abrir el mundo",
				      QString::fromUtf8(error.what()));
	}
}

void EditorWindow::saveWorld()
{
	bool ok;
	QString worldName = QInputDialog::getText(
		this, "Guardar mundo",
		"Ingresá el nombre del mundo:", QLineEdit::Normal,
		QString::fromStdString(world.getName()), &ok);
	if (!ok || worldName.trimmed().isEmpty()) {
		return;
	}
	world.setName(worldName.trimmed().toStdString());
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
		WorldSerializer::save(world, sheet, path.toStdString());
		QMessageBox::information(this, "Mundo guardado",
					 "El mundo se guardó correctamente.");
	} catch (const std::exception &error) {
		QMessageBox::critical(this, "Error al guardar",
				      QString::fromUtf8(error.what()));
	}
}

Map &EditorWindow::currentMap()
{
	switch (currentType) {
	case MapType::Farm:
		return world.getFarm();
	case MapType::HomeInterior:
		return world.getHomeInteriorTemplate();
	case MapType::Town:
		return world.getTown();
	case MapType::Cavern:
		return world.getCavernLevel(currentCavernLevel);
	}
	return world.getFarm();
}

void EditorWindow::resizeMap(bool row, bool atStart, bool add)
{
	Map &map = currentMap();
	int size = row ? map.getHeight() : map.getWidth();
	if (add && size >= MAX_MAP_SIZE) {
		QMessageBox::warning(this, "Tamaño máximo",
				     "El mapa ya alcanzó el tamaño máximo.");
		return;
	}
	if (!add) {
		if (size <= MIN_MAP_SIZE) {
			QMessageBox::warning(
				this, "Tamaño mínimo",
				"El mapa ya alcanzó el tamaño mínimo.");
			return;
		}
		auto answer = QMessageBox::question(
			this, "Eliminar",
			row ? "Se eliminará la fila y todo lo que contenga. ¿Continuar?" :
			      "Se eliminará la columna y todo lo que contenga. ¿Continuar?");
		if (answer != QMessageBox::Yes) {
			return;
		}
	}
	if (row) {
		add ? map.insertRow(atStart) : map.removeRow(atStart);
	} else {
		add ? map.insertColumn(atStart) : map.removeColumn(atStart);
	}
	mapView->setMap(map);
}

void EditorWindow::toolsBar()
{
	QToolBar *herramientas = addToolBar("Herramientas");
	herramientas->setMovable(false);
	herramientas->setIconSize(QSize(20, 20));
	QAction *accionSalir = herramientas->addAction("Salir");
	QAction *accionAbrir = herramientas->addAction("Abrir mapa");
	QAction *accionGuardar = herramientas->addAction("Guardar mapa");
	QAction *accionValidar = herramientas->addAction("Verificar mapa");
	herramientas->addSeparator();

	connect(accionSalir, &QAction::triggered, this, &QWidget::close);
	connect(accionAbrir, &QAction::triggered, this,
		&EditorWindow::openWorld);
	connect(accionGuardar, &QAction::triggered, this,
		&EditorWindow::saveWorld);
	connect(accionValidar, &QAction::triggered, this, [this]() {
		std::string error;
		if (world.validate(error)) {
			QMessageBox::information(
				this, "Mapa válido",
				"El mapa cumple todos los requisitos.");
		} else {
			QMessageBox::warning(this, "Mapa inválido",
					     QString::fromStdString(error));
		}
	});

	QAction *select = herramientas->addAction("Seleccionar");
	eraseAction = herramientas->addAction("Borrar");

	select->setCheckable(true);
	eraseAction->setCheckable(true);

	auto *group = new QActionGroup(this);
	group->setExclusive(true);
	group->addAction(select);
	group->addAction(eraseAction);
	select->setChecked(true);

	QMenu *sizeMenu = menuBar()->addMenu("Tamaño del mapa");
	auto addAction = [this, sizeMenu](const QString &text, bool row,
					  bool atStart, bool add) {
		connect(sizeMenu->addAction(text), &QAction::triggered, this,
			[this, row, atStart, add]() {
				resizeMap(row, atStart, add);
			});
	};
	addAction("Agregar fila arriba", true, true, true);
	addAction("Agregar fila abajo", true, false, true);
	addAction("Agregar columna a la izquierda", false, true, true);
	addAction("Agregar columna a la derecha", false, false, true);
	addAction("Eliminar fila de arriba", true, true, false);
	addAction("Eliminar fila de abajo", true, false, false);
	addAction("Eliminar columna de la izquierda", false, true, false);
	addAction("Eliminar columna de la derecha", false, false, false);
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

void EditorWindow::createCavernSelector()
{
	cavernLevelSelector = new QComboBox(this);
	for (int i = 1; i <= 10; i++) {
		cavernLevelSelector->addItem(QString("Nivel %1").arg(i));
	}
	connect(cavernLevelSelector, &QComboBox::currentIndexChanged, this,
		[this](int index) {
			if (index < 0) {
				return;
			}
			currentCavernLevel = index + 1;
			if (currentType == MapType::Cavern) {
				mapView->setMap(world.getCavernLevel(
					currentCavernLevel));
			}
		});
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
		updateZoomLabel();
	});
	connect(zoomOutButton, &QPushButton::clicked, this, [this]() {
		mapView->zoomOut();
		updateZoomLabel();
	});
	connect(resetZoomButton, &QPushButton::clicked, this, [this]() {
		mapView->setZoom(1.0);
		updateZoomLabel();
	});
}

void EditorWindow::updateZoomLabel()
{
	zoomLabel->setText(
		QString("%1%").arg(static_cast<int>(mapView->getZoom() * 100)));
}

void EditorWindow::changeZone(MapType type)
{
	currentType = type;
	cavernLevelSelector->setVisible(type == MapType::Cavern);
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
		cavernLevelSelector->show();
		mapView->setMap(world.getCavernLevel(currentCavernLevel));
		break;
	}
	double initialZoom = 1.0;
	mapView->setZoom(initialZoom);
	updateZoomLabel();
	updateOptions(type);
}

QStringList EditorWindow::getCategories(MapType type)
{
	switch (type) {
	case MapType::Farm:
		return { "Terreno", "Objetos", "Estructuras" };
	case MapType::HomeInterior:
		return { "Pisos y paredes", "Objetos" };
	case MapType::Town:
		return { "Terreno", "Objetos", "Estructuras", "NPCs" };
	case MapType::Cavern:
		return { "Pisos y paredes", "Objetos", "Entradas y salidas" };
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
	createCavernSelector();
	mainLayout->addWidget(zoneSelector);
	mainLayout->addWidget(cavernLevelSelector);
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
