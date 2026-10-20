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

void EditorWindow::createWorld()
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
		&EditorWindow::createWorld);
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
	clearOptions();
	auto *layout = qobject_cast<QVBoxLayout *>(optPanel->layout());
	auto *title = new QLabel("Categorías", optPanel);
	layout->addWidget(title);
	const QStringList categories = getCategories(type);
	for (const QString &category : categories) {
		auto *button = new QPushButton(category, optPanel);
		layout->addWidget(button);
		connect(button, &QPushButton::clicked, this,
			[this, category]() { showCategoryOptions(category); });
	}
	layout->addStretch();
}

void EditorWindow::clearOptions()
{
	QLayout *layout = optPanel->layout();
	while (QLayoutItem *item = layout->takeAt(0)) {
		if (QWidget *widget = item->widget()) {
			delete widget;
		}
		delete item;
	}
}

void EditorWindow::addTileOption(const QString &name, const QPixmap &sprite,
				 const Tile &tile)
{
	auto *layout = qobject_cast<QVBoxLayout *>(optPanel->layout());
	auto *button = new QPushButton(optPanel);
	button->setText(name);
	button->setIcon(QIcon(sprite.scaled(48, 48, Qt::KeepAspectRatio,
					    Qt::FastTransformation)));
	button->setIconSize(QSize(48, 48));
	button->setMinimumHeight(60);
	layout->addWidget(button);
	connect(button, &QPushButton::clicked, this, [this, tile]() {
		mapView->setSelectedTile(tile);
		statusBar()->showMessage("Tile seleccionado");
	});
}

void EditorWindow::createTile(const QString &type, const QPixmap &tileset,
			      TilesetType tilesetType, GroundType groundType,
			      int x, int y, int width, int height)
{
	Tile tile;
	tile.tileset = tilesetType;
	tile.ground = groundType;
	tile.spriteX = x;
	tile.spriteY = y;
	QPixmap sprite = tileset.copy(x, y, width, height);
	mapView->addSprite(tile, sprite);
	addTileOption(type, sprite, tile);
}

void EditorWindow::showFarmGroundOptions()
{
	const QPixmap &tileset_ground = assetsManager.getPixMap(
		AssetPaths::Farm::Environment::Enviroment);
	const QPixmap &ground =
		assetsManager.getPixMap(AssetPaths::Farm::Environment::Ground);
	createTile("Hierba", ground, TilesetType::FarmGround, GroundType::Grass,
		   32, 32, 16, 16);
	createTile("Borde", ground, TilesetType::FarmGround, GroundType::Ground,
		   16, 48, 16, 16);
	createTile("Camino horizontal", ground, TilesetType::FarmGround,
		   GroundType::Road, 0, 320, 16, 16);
	createTile("Camino vertical", ground, TilesetType::FarmGround,
		   GroundType::Road, 128, 320, 16, 16);
	createTile("Agua", tileset_ground, TilesetType::FarmEnvironment,
		   GroundType::Water, 0, 160, 16, 16);
}

void EditorWindow::showCategoryOptions(const QString &category)
{
	clearOptions();
	auto *layout = qobject_cast<QVBoxLayout *>(optPanel->layout());
	layout->addWidget(new QLabel(category, optPanel));
	statusBar()->showMessage("Categoría seleccionada: " + category);
	switch (currentType) {
	case MapType::Farm:
		if (category == "Terreno") {
			showFarmGroundOptions();
		} else if (category == "Objetos") {
			// cultivos, arbustos, arboles

		} else if (category == "Estructuras") {
			// cabañas, casas, etc

		} else {
			// decoracion
		}
		break;
	case MapType::HomeInterior:
		// pisos y paredes, objetos, decoracion
		break;
	case MapType::Town:
		// terreno, estructuras, objetos, decoracion
		break;
	case MapType::Cavern:
		// pisos y paredes, trampas, minerales, objetos, entradas y salidas
		break;
	default:
		break;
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
	contentLayout->addWidget(optPanel);
	mapView = new MapView(&world.getFarm(), assetsManager);
	auto *scrollArea = new QScrollArea(central);
	scrollArea->setWidget(mapView);
	scrollArea->setWidgetResizable(false);
	scrollArea->setAlignment(Qt::AlignCenter);
	contentLayout->addWidget(scrollArea, 1);
	mainLayout->addLayout(contentLayout);
	setCentralWidget(central);
	updateOptions(currentType);
}
