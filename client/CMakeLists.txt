# add_subdirectory(connection)

target_sources(sv_client
        PRIVATE
        src/main.cpp
        src/client.cpp

        src/model/world_state.cpp
        src/model/players_state.cpp
        src/model/map_state.cpp
        src/model/chat_state.cpp
        src/model/community_state.cpp
        src/model/menu_state.cpp
        src/model/settings_state.cpp
        src/model/chest_state.cpp
        src/model/world_map_state.cpp
        src/model/sleep_state.cpp
        src/model/dialog_state.cpp
        src/model/inventory.cpp

        src/model/entities/player.cpp
        src/model/actions/tool_action.cpp

        src/sound/sound_manager.cpp
        src/sound/sound_resources.cpp

        src/view/animation/animation.cpp
        src/view/SDL/texture_manager.cpp
        src/view/SDL/sprite_factory.cpp
        src/view/SDL/system_cursor.cpp
        src/view/SDL/game_window.cpp
        src/view/SDL/canvas.cpp
        src/view/SDL/font_manager.cpp

        src/view/catalogs/farmer_catalog.cpp
        src/view/catalogs/clothes_catalog.cpp
        src/view/catalogs/item_catalog.cpp
        src/view/catalogs/hud_catalog.cpp
        src/view/catalogs/crop_catalog.cpp
        src/view/catalogs/mineral_catalog.cpp
        src/view/catalogs/dungeon_catalog.cpp
        src/view/catalogs/enemy_catalog.cpp
        src/view/catalogs/animal_catalog.cpp
        src/view/catalogs/map_catalog.cpp
        src/view/catalogs/decoration_catalog.cpp

        src/controller/game_controller.cpp
        src/controller/chat/parser.cpp
        src/controller/input/movement_controller.cpp
        src/controller/input/hotbar_controller.cpp
        src/controller/input/click_controller.cpp
        src/controller/input/dialog_controller.cpp
        src/controller/input/community_controller.cpp
        src/controller/input/menu_controller.cpp
        src/controller/input/settings_controller.cpp
        src/controller/input/chest_controller.cpp
        src/controller/input/world_map_controller.cpp
        src/controller/input/sleep_controller.cpp
        src/controller/chat/chat_controller.cpp
        src/controller/handler/smessage_handler.cpp

        src/net/client_protocol.cpp
        src/net/client_sender.cpp
        src/net/client_receiver.cpp
        src/net/lobby_handler.cpp

        src/view/entities/player_view.cpp
        src/view/entities/map_view.cpp
        src/view/entities/crop_view.cpp
        src/view/entities/mineral_view.cpp
        src/view/entities/dungeon_view.cpp
        src/view/entities/enemy_view.cpp
        src/view/entities/blood_view.cpp
        src/view/entities/chest_lid_view.cpp
        src/view/entities/animal_view.cpp
        src/view/entities/world_layer.cpp
        src/view/world_view.cpp
        src/view/render/night_filter.cpp
        src/view/resources.cpp

        src/view/HUD/overlay/chat_view.cpp
        src/view/HUD/overlay/clock_view.cpp
        src/view/HUD/overlay/cursor_view.cpp
        src/view/HUD/overlay/gold_view.cpp
        src/view/HUD/overlay/gold_popup_view.cpp
        src/view/HUD/overlay/name_tag_view.cpp
        src/view/HUD/overlay/hotbar_view.cpp
        src/view/HUD/hud_layer.cpp
        src/view/HUD/panels/modal_view.cpp
        src/view/HUD/panels/menu_view.cpp
        src/view/HUD/panels/settings_view.cpp
        src/view/HUD/panels/chest_view.cpp
        src/view/HUD/world_map/world_map_view.cpp
        src/view/HUD/panels/sleep_view.cpp
        src/view/HUD/world_map/world_map_layout.cpp
        src/view/HUD/world_map/map_miniature.cpp
        src/view/HUD/widgets/slot_view.cpp
        src/view/HUD/panels/community_view.cpp
        src/view/HUD/widgets/nine_slice.cpp
        src/view/HUD/widgets/text_label.cpp
        src/view/HUD/overlay/vitals_view.cpp
        src/view/render/camera.cpp
        src/view/render/z_renderer.cpp
        src/view/render/drawable.cpp

        src/lobby/lobby_window.cpp
        src/lobby/connect_window.cpp
        src/lobby/customize_window.cpp
        src/lobby/settings_window.cpp
        src/lobby/games_window.cpp
        src/lobby/loading_window.cpp
        src/lobby/resources.qrc
        src/lobby/style.cpp
        src/lobby/character/character_options.cpp
        src/lobby/character/character_render.cpp

        PUBLIC
        src/client.h

        src/sound/sound_manager.h
        src/sound/sound_resources.h
        src/sound/sound_constants.h

        src/model/world_state.h
        src/model/players_state.h
        src/model/map_state.h
        src/model/chat_state.h
        src/model/community_state.h
        src/model/menu_state.h
        src/model/settings_state.h
        src/model/chest_state.h
        src/model/world_map_state.h
        src/model/sleep_state.h
        src/model/dialog_state.h
        src/model/inventory.h
        src/model/entities/player.h

        src/view/entities/player_view.h
        src/view/entities/map_view.h
        src/view/entities/crop_view.h
        src/view/entities/mineral_view.h
        src/view/entities/dungeon_view.h
        src/view/entities/enemy_view.h
        src/view/entities/blood_view.h
        src/view/entities/chest_lid_view.h
        src/view/entities/animal_view.h
        src/view/entities/world_layer.h
        src/view/world_view.h
        src/view/resources.h

        src/view/animation/animation.h
        src/view/animation/enemy_pose.h
        src/view/SDL/window_config.h
        src/view/SDL/texture_manager.h
        src/view/SDL/sprite.h
        src/view/SDL/sprite_factory.h
        src/view/SDL/system_cursor.h
        src/view/SDL/game_window.h
        src/view/SDL/canvas.h
        src/view/SDL/font_manager.h

        src/view/sprite_layout.h
        src/view/constants/layout.h
        src/view/constants/sheets.h
        src/view/constants/sprite_sizes.h
        src/view/constants/style.h
        src/view/constants/texts.h
        src/view/constants/tiles.h
        src/view/catalogs/farmer_catalog.h
        src/view/catalogs/clothes_catalog.h
        src/customization/clothes_sheets.h
        src/view/catalogs/item_catalog.h
        src/view/catalogs/hud_catalog.h
        src/view/catalogs/crop_catalog.h
        src/view/catalogs/mineral_catalog.h
        src/view/catalogs/dungeon_catalog.h
        src/view/catalogs/enemy_catalog.h
        src/view/catalogs/animal_catalog.h
        src/view/catalogs/map_catalog.h
        src/view/catalogs/decoration_catalog.h

        src/controller/game_controller.h
        src/controller/chat/parser.h
        src/controller/input/movement_controller.h
        src/controller/input/hotbar_controller.h
        src/controller/input/click_controller.h
        src/controller/input/dialog_controller.h
        src/controller/input/community_controller.h
        src/controller/input/menu_controller.h
        src/controller/input/settings_controller.h
        src/controller/input/chest_controller.h
        src/controller/input/world_map_controller.h
        src/controller/input/sleep_controller.h
        src/controller/chat/chat_controller.h
        src/controller/handler/smessage_handler.h

        src/net/client_protocol.h
        src/net/client_sender.h
        src/net/client_receiver.h
        src/net/lobby_handler.h

        src/view/HUD/overlay/chat_view.h
        src/view/HUD/overlay/clock_view.h
        src/view/HUD/overlay/cursor_view.h
        src/view/HUD/overlay/gold_view.h
        src/view/HUD/overlay/gold_popup_view.h
        src/view/HUD/overlay/name_tag_view.h
        src/view/HUD/overlay/hotbar_view.h
        src/view/HUD/hud_layer.h
        src/view/HUD/panels/modal_view.h
        src/view/HUD/panels/menu_view.h
        src/view/HUD/panels/settings_view.h
        src/view/HUD/panels/chest_view.h
        src/view/HUD/world_map/world_map_view.h
        src/view/HUD/panels/sleep_view.h
        src/view/HUD/world_map/world_map_layout.h
        src/view/HUD/world_map/map_miniature.h
        src/view/HUD/world_map/world_map_constants.h
        src/view/HUD/widgets/slot_view.h
        src/view/HUD/panels/community_view.h
        src/view/HUD/widgets/nine_slice.h
        src/view/HUD/widgets/text_label.h
        src/view/HUD/overlay/vitals_view.h
        src/view/render/camera.h
        src/view/render/z_renderer.h
        src/view/render/drawable.h
        src/view/render/health_bar.h
        src/view/render/night_filter.h

        src/lobby/lobby_window.h
        src/lobby/connect_window.h
        src/lobby/customize_window.h
        src/lobby/settings_window.h
        src/lobby/games_window.h
        src/lobby/loading_window.h
        src/lobby/style.h
        src/lobby/character/character_options.h
        src/lobby/character/character_render.h
        src/lobby/character/utils.h
)

target_link_libraries(sv_client
        # connection
        Qt${QT_VERSION_MAJOR}::Widgets
        tomlplusplus::tomlplusplus)
