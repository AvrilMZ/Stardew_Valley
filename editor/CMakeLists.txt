cmake_minimum_required(VERSION 3.24)

set(PROJECT_SOURCES
	main.cpp
	editor_window.h
	editor_window.cpp
	map.h
	map.cpp
	map_view.h
	map_view.cpp
	resources.qrc
)

target_sources(sv_editor PRIVATE ${PROJECT_SOURCES})

target_link_libraries(sv_editor Qt${QT_VERSION_MAJOR}::Widgets tomlplusplus::tomlplusplus)
