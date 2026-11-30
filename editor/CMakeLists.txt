cmake_minimum_required(VERSION 3.24)

set(PROJECT_SOURCES
	main.cpp

	app/editor_window.h
	app/editor_window.cpp

	model/core/utils.h
	model/core/map.h
	model/core/map.cpp
	model/core/map_geometry.h
	model/core/map_geometry.cpp
	model/core/world.h
	model/core/world.cpp
	model/core/world_helpers.h
	model/core/world_helpers.cpp
	model/core/map_provider.h
	model/core/map_provider.cpp
	model/core/brush.h
	model/core/brush.cpp

	model/assets/assets_manager.h
	model/assets/assets_manager.cpp
	model/assets/cell_factory.h
	model/assets/cell_factory.cpp
	model/assets/sprite_sheet.h
	model/assets/sprite_sheet.cpp
	model/assets/asset_utils.h
	model/assets/asset_utils.cpp
	model/assets/category_catalog.h
	model/assets/category_catalog.cpp

	model/io/world_serializer.h
	model/io/world_serializer.cpp
	model/io/serializer_helpers.h
	model/io/serializer_helpers.cpp

	editing/history/map_history.h
	editing/history/map_history.cpp
	editing/tools/map_painter.h
	editing/tools/map_painter.cpp
	editing/tools/map_resize_controller.h
	editing/tools/map_resize_controller.cpp

	editing/validation/world_validator.h
	editing/validation/world_validator.cpp

	ui/widgets/asset_button.h
	ui/widgets/asset_button.cpp
	ui/widgets/map_view.h
	ui/widgets/map_view.cpp
	ui/widgets/options_panel.h
	ui/widgets/options_panel.cpp
	ui/widgets/resize_bar.h
	ui/widgets/resize_bar.cpp
	ui/widgets/selected_asset_panel.h
	ui/widgets/selected_asset_panel.cpp
	ui/widgets/zone_selector.h
	ui/widgets/zone_selector.cpp
	ui/widgets/zoom_bar.h
	ui/widgets/zoom_bar.cpp

	ui/controllers/editor_actions.h
	ui/controllers/editor_actions.cpp
	ui/controllers/editor_style.h
	ui/controllers/editor_style.cpp
	ui/controllers/world_file_controller.h
	ui/controllers/world_file_controller.cpp
)

target_include_directories(sv_editor PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/app
	${CMAKE_CURRENT_SOURCE_DIR}/model/core
	${CMAKE_CURRENT_SOURCE_DIR}/model/assets
	${CMAKE_CURRENT_SOURCE_DIR}/model/io
	${CMAKE_CURRENT_SOURCE_DIR}/editing/history
	${CMAKE_CURRENT_SOURCE_DIR}/editing/tools
	${CMAKE_CURRENT_SOURCE_DIR}/editing/validation
	${CMAKE_CURRENT_SOURCE_DIR}/ui/widgets
	${CMAKE_CURRENT_SOURCE_DIR}/ui/controllers
)

target_sources(sv_editor PRIVATE ${PROJECT_SOURCES})

target_link_libraries(sv_editor Qt${QT_VERSION_MAJOR}::Widgets tomlplusplus::tomlplusplus)
