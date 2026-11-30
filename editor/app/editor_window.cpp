#include "editor_window.h"
#include <QAction>
#include <QHBoxLayout>
#include <QScrollArea>
#include "category_catalog.h"

EditorWindow::EditorWindow(QWidget *parent)
	: QMainWindow(parent)
	, world("Nuevo mundo")
	, assets_manager()
	, sheet(assets_manager)
	, map_provider(world)
{
	sheet.preload_sprites();
	setWindowTitle("Stardew Valley - Editor de mapas");
	resize(WIDTH_EDITOR_WINDOW, HEIGHT_EDITOR_WINDOW);
	setMinimumSize(900, 560);

	actions = new EditorActions(this);
	file_controller = new WorldFileController(world, sheet, this, this);
	resize_controller = new MapResizeController(this);
	create_central_panel();

	connect(actions, &EditorActions::exit_requested, this, &QWidget::close);
	connect(actions, &EditorActions::open_requested, file_controller,
		&WorldFileController::open);
	connect(actions, &EditorActions::save_requested, file_controller,
		&WorldFileController::save);
	connect(file_controller, &WorldFileController::world_loaded, this,
		&EditorWindow::on_world_loaded);
	connect(actions, &EditorActions::undo_requested, map_view,
		&MapView::undo);
	connect(map_view, &MapView::undo_availability_changed,
		actions->get_undo_action(), &QAction::setEnabled);
	connect(actions, &EditorActions::erase_mode_toggled, map_view,
		&MapView::set_erase_mode);
	connect(resize_bar, &ResizeBar::resize_requested, this,
		&EditorWindow::on_resize_requested);
	connect(resize_bar, &ResizeBar::clear_requested, map_view,
		&MapView::clear_map);
}

void EditorWindow::on_world_loaded()
{
	map_view->clear_history();
	change_zone(map_provider.get_zone());
}

void EditorWindow::on_resize_requested(const int width, const int height)
{
	Map &map = map_provider.current();
	if (map.get_width() == width && map.get_height() == height) {
		return;
	}
	// Toda la redimensión cuenta como una sola acción.
	map_view->save_undo_point();
	if (resize_controller->resize(map, width, height)) {
		map_view->set_map(map);
	}
	resize_bar->set_size(map.get_width(), map.get_height());
}

void EditorWindow::on_category_selected(const QString &category)
{
	opt_panel->show_category_options(map_provider.get_zone(), category);
}

void EditorWindow::on_back_to_categories()
{
	update_options(map_provider.get_zone());
}

void EditorWindow::on_cavern_level_changed(const int level)
{
	map_provider.set_cavern_level(level);
	if (map_provider.get_zone() == MapType::Cavern) {
		map_view->set_map(map_provider.current());
	}
}

void EditorWindow::change_zone(const MapType type)
{
	map_provider.set_zone(type);
	zone_selector->set_cavern_level_visible(type == MapType::Cavern);
	map_view->set_map(map_provider.current());
	zoom_bar->reset_zoom();
	update_options(type);
}

void EditorWindow::update_options(const MapType type)
{
	opt_panel->show_categories(CategoryCatalog::for_zone(type));
}

void EditorWindow::create_options_area(QWidget *parent, QHBoxLayout *content)
{
	auto *scroll = new QScrollArea(parent);
	scroll->setFixedWidth(240);
	scroll->setWidgetResizable(true);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	opt_panel = new OptionsPanel(sheet, scroll);
	scroll->setWidget(opt_panel);
	content->addWidget(scroll);
}

QWidget *EditorWindow::create_map_area(QWidget *parent, QHBoxLayout *content)
{
	auto *container = new QWidget(parent);
	auto *layout = new QVBoxLayout(container);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);

	map_view = new MapView(&world.get_farm(), sheet);
	resize_bar = new ResizeBar(container);
	resize_bar->set_size(world.get_farm().get_width(),
			     world.get_farm().get_height());
	connect(map_view, &MapView::map_size_changed, resize_bar,
		&ResizeBar::set_size);
	layout->addWidget(resize_bar);

	zoom_bar = new ZoomBar(container);
	layout->addWidget(zoom_bar);
	connect(zoom_bar, &ZoomBar::zoom_changed, map_view, &MapView::set_zoom);

	auto *scroll = new QScrollArea(container);
	scroll->setWidget(map_view);
	scroll->setAlignment(Qt::AlignCenter);
	scroll->setWidgetResizable(false);
	layout->addWidget(scroll, 1);
	content->addWidget(container, 1);
	return container;
}

void EditorWindow::connect_options_signals()
{
	connect(opt_panel, &OptionsPanel::tile_selected, map_view,
		&MapView::set_selected_tile);
	connect(opt_panel, &OptionsPanel::npc_selected, map_view,
		&MapView::set_selected_npc);
	connect(opt_panel, &OptionsPanel::category_selected, this,
		&EditorWindow::on_category_selected);
	connect(opt_panel, &OptionsPanel::back_to_categories, this,
		&EditorWindow::on_back_to_categories);
}

void EditorWindow::connect_zone_signals()
{
	connect(zone_selector, &ZoneSelector::zone_changed, this,
		&EditorWindow::change_zone);
	connect(zone_selector, &ZoneSelector::cavern_level_changed, this,
		&EditorWindow::on_cavern_level_changed);
}

void EditorWindow::create_central_panel()
{
	QWidget *central = new QWidget(this);
	auto *main_layout = new QVBoxLayout(central);
	main_layout->setContentsMargins(8, 8, 8, 8);
	main_layout->setSpacing(8);
	zone_selector = new ZoneSelector(central);
	main_layout->addWidget(zone_selector);

	auto *content_layout = new QHBoxLayout();
	content_layout->setSpacing(8);
	create_options_area(central, content_layout);
	create_map_area(central, content_layout);
	connect_options_signals();
	connect_zone_signals();

	main_layout->addLayout(content_layout);
	setCentralWidget(central);
	update_options(map_provider.get_zone());
}
