cmake_minimum_required(VERSION 3.25)

project(dilemma LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
string(REPLACE "/Ob1" "/Ob3" CMAKE_CXX_FLAGS_RELWITHDEBINFO "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/Gw>")
add_link_options(/INCREMENTAL:NO /OPT:REF /OPT:ICF)

find_package(safetyhook CONFIG REQUIRED)
find_package(unofficial-asiosdk CONFIG REQUIRED)
find_package(Catch2 3 CONFIG REQUIRED)
find_package(md4c CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)
find_package(unordered_dense CONFIG REQUIRED)

add_library(asio_host STATIC)
target_link_libraries(asio_host PRIVATE unofficial::asiosdk::host)
target_include_directories(asio_host
                           PUBLIC $<TARGET_PROPERTY:unofficial::asiosdk::host,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_options(asio_host PRIVATE /W0)

set(shared_sources
    src/core/afp_math.cpp
    src/core/afp_frame_tags.cpp
    src/core/afp_pose.cpp
    src/core/afp_clip_params.cpp
    src/core/afp_clip_steps.cpp
    src/core/clip_follow.cpp
    src/core/clip_handles.cpp
    src/core/vertex_colors.cpp
    src/core/written_colors.cpp
    src/core/used_draws.cpp
    src/core/approach.cpp
    src/core/asio_output.cpp
    src/core/carried_request.cpp
    src/core/config.cpp
    src/core/cue_repeats.cpp
    src/core/cut_rects.cpp
    src/core/device_clock.cpp
    src/core/dsound_buffer.cpp
    src/core/dsound_emu.cpp
    src/core/key_taps.cpp
    src/core/keypad_presses.cpp
    src/core/knob_filter.cpp
    src/core/display_sync.cpp
    src/core/glide.cpp
    src/core/lane_place.cpp
    src/core/menu_poses.cpp
    src/core/glyph_line.cpp
    src/core/https_get.cpp
    src/core/early_late.cpp
    src/core/lobby_songs.cpp
    src/core/menu_ticks.cpp
    src/core/output_pairs.cpp
    src/core/ring_view.cpp
    src/core/song_tick.cpp
    src/core/song_watch.cpp
    src/core/sort_dial.cpp
    src/core/relocations.cpp
    src/core/release_feed.cpp
    src/core/s3v_file.cpp
    src/core/song_folder.cpp
    src/core/song_files.cpp
    src/core/release_notes.cpp
    src/core/release_page.cpp
    src/core/release_version.cpp
    src/core/song_clock.cpp
    src/core/millisecond_text.cpp
    src/core/offset_text.cpp
    src/core/song_position.cpp
    src/core/wasapi_emu.cpp
    src/core/room_poses.cpp
    src/core/song_halves.cpp
    src/core/tick_grid.cpp
    src/core/two_dx_file.cpp
    src/core/wave_sound.cpp
    src/features/afp_frame_writes.cpp
    src/features/afp_halfway.cpp
    src/features/afp_layer_builds.cpp
    src/features/afp_layer_interp.cpp
    src/features/afp_layers.cpp
    src/features/afp_pose_reads.cpp
    src/features/boot_version_row.cpp
    src/features/clip_sprites.cpp
    src/features/drawn_counters.cpp
    src/features/picture_pace.cpp
    src/features/placing_steps.cpp
    src/features/freed_blocks.cpp
    src/features/machine_handover.cpp
    src/features/knob_input.cpp
    src/features/release_check.cpp
    src/features/release_screen.cpp
    src/features/letter_pictures.cpp
    src/features/fast_slow_options.cpp
    src/features/keypad_taps.cpp
    src/features/menu_countdown.cpp
    src/features/near_timing.cpp
    src/features/pin_box.cpp
    src/features/play_offsets.cpp
    src/features/profile_settings.cpp
    src/features/sub_screen_link.cpp
    src/features/sub_screen_settings.cpp
    src/hook/avs_files.cpp
    src/hook/build.cpp
    src/hook/display_scan.cpp
    src/hook/game_log.cpp
    src/hook/own_files.cpp
    src/hook/game_module.cpp
    src/hook/qpc_wait.cpp
    src/sub_screen/asset_library.cpp
    src/sub_screen/byte_view.cpp
    src/sub_screen/common_frame.cpp
    src/sub_screen/contact_tracker.cpp
    src/sub_screen/display.cpp
    src/sub_screen/file_bytes.cpp
    src/sub_screen/glyph_painter.cpp
    src/sub_screen/glyph_store.cpp
    src/sub_screen/heads.cpp
    src/sub_screen/home_page.cpp
    src/sub_screen/ifs_package.cpp
    src/sub_screen/image_file.cpp
    src/sub_screen/kana.cpp
    src/sub_screen/kbin.cpp
    src/sub_screen/keyboard_keys.cpp
    src/sub_screen/large_jacket.cpp
    src/sub_screen/layer.cpp
    src/sub_screen/letter_atlas.cpp
    src/sub_screen/list_scroll.cpp
    src/sub_screen/lz77.cpp
    src/sub_screen/main_screen_place.cpp
    src/sub_screen/main_screen_touch.cpp
    src/sub_screen/mesh_shape.cpp
    src/sub_screen/movie.cpp
    src/sub_screen/movie_clip.cpp
    src/sub_screen/movie_script.cpp
    src/sub_screen/number_pad.cpp
    src/sub_screen/panel_pieces.cpp
    src/sub_screen/png_file.cpp
    src/sub_screen/options_page.cpp
    src/sub_screen/music_database.cpp
    src/sub_screen/panel.cpp
    src/sub_screen/panel_files.cpp
    src/sub_screen/panel_loader.cpp
    src/sub_screen/badge_places.cpp
    src/sub_screen/picture.cpp
    src/sub_screen/quad_renderer.cpp
    src/sub_screen/scroll_bar.cpp
    src/sub_screen/search_keyboard.cpp
    src/sub_screen/search_page.cpp
    src/sub_screen/session.cpp
    src/sub_screen/setting_menu.cpp
    src/sub_screen/setting_slider.cpp
    src/sub_screen/song.cpp
    src/sub_screen/song_records.cpp
    src/sub_screen/song_search.cpp
    src/sub_screen/sub_screen.cpp
    src/sub_screen/strip.cpp
    src/sub_screen/text.cpp
    src/sub_screen/texture_package.cpp
    src/sub_screen/texture_sheet.cpp
    src/sub_screen/timer_digits.cpp
    src/sub_screen/touch_area.cpp
    src/sub_screen/touch_button.cpp
    src/sub_screen/touch_effects.cpp
    src/sub_screen/touch_input.cpp
    src/sub_screen/typed_words.cpp
    src/sub_screen/window.cpp
)
set(x86_sources
    src/core/rtti.cpp
    src/features/afp_clips.cpp
    src/features/afp_layer_builds_x86.cpp
    src/features/afp_layer_hooks_x86.cpp
    src/features/amp_volume.cpp
    src/features/asio_device.cpp
    src/features/fast_slow_indicator.cpp
    src/features/input_hold.cpp
    src/features/lane_speed_choice.cpp
    src/features/pin_box_x86.cpp
    src/features/system_sound_x86.cpp
    src/features/knob_queries_x86.cpp
    src/features/laser_places.cpp
    src/features/light_patterns.cpp
    src/features/machine_hold.cpp
    src/features/network_pump.cpp
    src/features/offset_rows.cpp
    src/features/pin_digits.cpp
    src/features/preview_player.cpp
    src/features/resumed_tasks.cpp
    src/features/scene_phases.cpp
    src/features/switch_holds.cpp
    src/features/status_reads.cpp
    src/features/chart_ticks.cpp
    src/features/demo_end.cpp
    src/features/known_files.cpp
    src/features/song_previews.cpp
    src/features/song_tick_clock.cpp
    src/features/step_holds.cpp
    src/features/closed_screens.cpp
    src/features/task_attaches.cpp
    src/features/tick_units.cpp
    src/games/booth/afp_interp.cpp
    src/games/booth/afp_objects.cpp
    src/games/booth/audio.cpp
    src/games/booth/console_fade.cpp
    src/games/booth/fast_slow.cpp
    src/games/booth/frame_loop.cpp
    src/games/booth/frame_pools.cpp
    src/games/booth/gameplay_rate.cpp
    src/games/booth/green_number.cpp
    src/games/booth/headphones.cpp
    src/games/booth/hi_speed_limit.cpp
    src/games/booth/hud_update.cpp
    src/games/booth/install.cpp
    src/games/booth/laser_scroll.cpp
    src/games/booth/lobby_jump.cpp
    src/games/booth/menu_clock.cpp
    src/games/booth/menu_countdown.cpp
    src/games/booth/menu_motion.cpp
    src/games/booth/menu_rate.cpp
    src/games/booth/music_select_steps.cpp
    src/games/booth/once_per_frame.cpp
    src/games/booth/play_offsets.cpp
    src/games/booth/result_steps.cpp
    src/games/booth/saved_offsets.cpp
    src/games/booth/scene_base.cpp
    src/games/booth/screen_done.cpp
    src/games/booth/snd_play.cpp
    src/games/booth/song_end_steps.cpp
    src/games/booth/song_frame_starts.cpp
    src/games/booth/song_previews.cpp
    src/games/booth/song_ticks.cpp
    src/games/booth/sort_dial_rate.cpp
    src/games/booth/state_frames.cpp
    src/games/booth/state_holds.cpp
    src/games/booth/status_reads.cpp
    src/games/booth/song_catalog.cpp
    src/games/booth/song_wheel.cpp
    src/games/booth/sub_screen.cpp
    src/games/booth/sub_screen_art.cpp
    src/games/booth/sub_screen_theme.cpp
    src/games/gravity_wars/appeal_card_fades.cpp
    src/games/gravity_wars/audio.cpp
    src/games/gravity_wars/clip_followers.cpp
    src/games/gravity_wars/clip_placing_steps.cpp
    src/games/gravity_wars/counting_draws.cpp
    src/games/gravity_wars/clip_tints.cpp
    src/games/gravity_wars/package_waits.cpp
    src/games/gravity_wars/song_monitor.cpp
    src/games/gravity_wars/decide_panel.cpp
    src/games/gravity_wars/known_files.cpp
    src/games/gravity_wars/letter_pictures.cpp
    src/games/gravity_wars/sound_buffers.cpp
    src/games/gravity_wars/song_previews.cpp
    src/games/gravity_wars/draw_queues.cpp
    src/games/gravity_wars/drawn_once.cpp
    src/games/gravity_wars/early_presses.cpp
    src/games/gravity_wars/chart_effects.cpp
    src/games/gravity_wars/edition.cpp
    src/games/gravity_wars/edition_hooks.cpp
    src/games/gravity_wars/frame_loop.cpp
    src/games/gravity_wars/halfway_placements.cpp
    src/games/gravity_wars/game_timing.cpp
    src/games/gravity_wars/headphones.cpp
    src/games/gravity_wars/heavenly_sub_screen_theme.cpp
    src/games/gravity_wars/hi_speed_limit.cpp
    src/games/gravity_wars/hud_glyphs.cpp
    src/games/gravity_wars/information_rows.cpp
    src/games/gravity_wars/map_pages.cpp
    src/games/gravity_wars/map_picture.cpp
    src/games/gravity_wars/install.cpp
    src/games/gravity_wars/judgement_display.cpp
    src/games/gravity_wars/lobby_folders.cpp
    src/games/gravity_wars/lobby_jump.cpp
    src/games/gravity_wars/lane_halfway.cpp
    src/games/gravity_wars/lane_places.cpp
    src/games/gravity_wars/lane_speed.cpp
    src/games/gravity_wars/menu_countdown.cpp
    src/games/gravity_wars/menu_motion.cpp
    src/games/gravity_wars/menu_motions.cpp
    src/games/gravity_wars/menu_replay_holds.cpp
    src/games/gravity_wars/offset_readouts.cpp
    src/games/gravity_wars/play_offsets.cpp
    src/games/gravity_wars/player_params.cpp
    src/games/gravity_wars/saved_offsets.cpp
    src/games/gravity_wars/screen_changes.cpp
    src/games/gravity_wars/second_poll.cpp
    src/games/gravity_wars/second_song_update.cpp
    src/games/gravity_wars/second_update.cpp
    src/games/gravity_wars/song_catalog.cpp
    src/games/gravity_wars/song_wheel.cpp
    src/games/gravity_wars/sub_screen.cpp
    src/games/gravity_wars/sub_screen_art.cpp
    src/games/gravity_wars/sub_screen_theme.cpp
    src/games/infinite_infection/afp_objects.cpp
    src/games/infinite_infection/fast_slow.cpp
    src/games/infinite_infection/frame_cues.cpp
    src/games/infinite_infection/frame_loop.cpp
    src/games/infinite_infection/gameplay_rate.cpp
    src/games/infinite_infection/headphones.cpp
    src/games/infinite_infection/hi_speed_limit.cpp
    src/games/infinite_infection/hud_steps.cpp
    src/games/infinite_infection/hud_update.cpp
    src/games/infinite_infection/menu_glides.cpp
    src/games/infinite_infection/menu_rate.cpp
    src/games/infinite_infection/once_per_frame.cpp
    src/games/infinite_infection/package_download.cpp
    src/games/infinite_infection/install.cpp
    src/games/infinite_infection/laser_scroll.cpp
    src/games/infinite_infection/lane_wobble.cpp
    src/games/infinite_infection/lobby_jump.cpp
    src/games/infinite_infection/menu_countdown.cpp
    src/games/infinite_infection/play_offsets.cpp
    src/games/infinite_infection/saved_offsets.cpp
    src/games/infinite_infection/scene_base.cpp
    src/games/infinite_infection/song_catalog.cpp
    src/games/infinite_infection/song_end.cpp
    src/games/infinite_infection/song_frame_starts.cpp
    src/games/infinite_infection/known_files.cpp
    src/games/infinite_infection/letter_pictures.cpp
    src/games/infinite_infection/song_previews.cpp
    src/games/infinite_infection/song_ticks.cpp
    src/games/infinite_infection/song_wheel.cpp
    src/games/infinite_infection/stage_loading.cpp
    src/games/infinite_infection/state_formulas.cpp
    src/games/infinite_infection/state_frames.cpp
    src/games/infinite_infection/state_holds.cpp
    src/games/infinite_infection/status_reads.cpp
    src/games/infinite_infection/sub_screen.cpp
    src/games/infinite_infection/sub_screen_art.cpp
    src/games/infinite_infection/sub_screen_theme.cpp
    src/games/infinite_infection/result_line.cpp
    src/hook/register_calls.cpp
    src/features/machine_runs.cpp
    src/games/installs_x86.cpp
)
set(x64_sources
    src/features/afp_layer_builds_x64.cpp
    src/features/afp_layer_hooks_x64.cpp
    src/features/knob_queries_x64.cpp
    src/features/pin_box_x64.cpp
    src/features/system_sound_x64.cpp
    src/games/installs_x64.cpp
    src/games/vivid_wave/appeal_card_fades.cpp
    src/games/vivid_wave/audio.cpp
    src/games/vivid_wave/clip_placing_steps.cpp
    src/games/vivid_wave/counting_draws.cpp
    src/games/vivid_wave/chart_effects.cpp
    src/games/vivid_wave/clip_followers.cpp
    src/games/vivid_wave/draw_queues.cpp
    src/games/vivid_wave/drawn_once.cpp
    src/games/vivid_wave/early_presses.cpp
    src/games/vivid_wave/frame_loop.cpp
    src/games/vivid_wave/generator_rows.cpp
    src/games/vivid_wave/room_slides.cpp
    src/games/vivid_wave/sprite_points.cpp
    src/games/vivid_wave/halfway_placements.cpp
    src/games/vivid_wave/hi_speed_limit.cpp
    src/games/vivid_wave/headphones.cpp
    src/games/vivid_wave/hud_glyphs.cpp
    src/games/vivid_wave/judgement_display.cpp
    src/games/vivid_wave/lane_speed.cpp
    src/games/vivid_wave/menu_countdown.cpp
    src/games/vivid_wave/player_settings.cpp
    src/games/vivid_wave/saved_settings.cpp
    src/games/vivid_wave/song_catalog.cpp
    src/games/vivid_wave/song_play.cpp
    src/games/vivid_wave/song_wheel.cpp
    src/games/vivid_wave/sub_screen.cpp
    src/games/vivid_wave/sub_screen_art.cpp
    src/games/vivid_wave/sub_screen_theme.cpp
    src/games/vivid_wave/timing_offsets.cpp
    src/games/vivid_wave/install.cpp
    src/games/vivid_wave/known_song_files.cpp
    src/games/vivid_wave/lane_halfway.cpp
    src/games/vivid_wave/lane_places.cpp
    src/games/vivid_wave/live2d_halfway.cpp
    src/games/vivid_wave/letter_pictures.cpp
    src/games/vivid_wave/lobby_jump.cpp
    src/games/vivid_wave/menu_motion.cpp
    src/games/vivid_wave/menu_motions.cpp
    src/games/vivid_wave/menu_replay_holds.cpp
    src/games/vivid_wave/result_fade.cpp
    src/games/vivid_wave/sliding_panels.cpp
    src/games/vivid_wave/screen_changes.cpp
    src/games/vivid_wave/second_poll.cpp
    src/games/vivid_wave/second_song_update.cpp
    src/games/vivid_wave/second_update.cpp
    src/games/vivid_wave/song_monitor.cpp
    src/games/vivid_wave/song_previews.cpp
    src/games/vivid_wave/text_atlas.cpp
    src/games/vivid_wave/text_lines.cpp
)
set(arch_sources ${x86_sources})
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(arch_sources ${x64_sources})
endif()
set(shader_dir "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${shader_dir}")
find_program(FXC fxc REQUIRED)
foreach(shader vertex pixel blue magenta pink gold lettering whitened greyed inked)
    set(profile ps_3_0)
    if(shader STREQUAL vertex)
        set(profile vs_3_0)
    endif()
    add_custom_command(
        OUTPUT "${shader_dir}/quad_${shader}_shader.h"
        COMMAND "${FXC}" /nologo /O3 /WX /T ${profile} /E ${shader}_main /Vn quad_${shader}_shader
                /Fh "${shader_dir}/quad_${shader}_shader.h" "${CMAKE_SOURCE_DIR}/shaders/quad.hlsl"
        DEPENDS shaders/quad.hlsl
        VERBATIM)
    list(APPEND shader_headers "${shader_dir}/quad_${shader}_shader.h")
endforeach()
add_library(dilemma_core STATIC ${shared_sources} ${arch_sources} ${shader_headers})
set(version_dir "${CMAKE_BINARY_DIR}/generated")
add_custom_target(dilemma_version
    COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}" "-DOUTPUT_DIR=${version_dir}"
            -P "${CMAKE_SOURCE_DIR}/cmake/version.cmake"
    BYPRODUCTS "${version_dir}/dilemma_version.h" "${version_dir}/dilemma_version.rc"
    VERBATIM)

add_dependencies(dilemma_core dilemma_version)
target_include_directories(dilemma_core PUBLIC src "${version_dir}" "${shader_dir}")
target_compile_definitions(dilemma_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dilemma_core PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/utf-8;/permissive->")
target_link_libraries(dilemma_core PUBLIC safetyhook::safetyhook asio_host avrt dxguid dmoguids strmiids ole32 windowscodecs winhttp gdi32 msacm32 winmm bcrypt
                                           md4c::md4c nlohmann_json::nlohmann_json pugixml::pugixml
                                           unordered_dense::unordered_dense)

set(asset_dir "${CMAKE_CURRENT_SOURCE_DIR}/assets/sub_screen")
set(assets "${asset_dir}/sub_screen.rc")
set_source_files_properties("${assets}" PROPERTIES
    INCLUDE_DIRECTORIES "${asset_dir}"
    OBJECT_DEPENDS "${asset_dir}/pictures.ifs;${asset_dir}/words.ttf;${asset_dir}/letters.bin;${asset_dir}/booth_song_names.xml")

add_library(dilemma SHARED src/dllmain.cpp "${version_dir}/dilemma_version.rc" "${assets}")
target_link_libraries(dilemma PRIVATE dilemma_core)

add_executable(dilemma_default_ini src/default_ini.cpp)
target_link_libraries(dilemma_default_ini PRIVATE dilemma_core)
add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/dilemma.ini"
    COMMAND dilemma_default_ini
    WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    DEPENDS dilemma_default_ini
    VERBATIM)
add_custom_target(dilemma_ini ALL DEPENDS "${CMAKE_BINARY_DIR}/dilemma.ini")

enable_testing()
set(test_sources
    tests/afp_math_test.cpp
    tests/afp_pose_test.cpp
    tests/asset_library_test.cpp
    tests/badge_places_test.cpp
    tests/afp_clip_params_test.cpp
    tests/clip_follow_test.cpp
    tests/clip_handles_test.cpp
    tests/vertex_colors_test.cpp
    tests/written_colors_test.cpp
    tests/used_draws_test.cpp
    tests/afp_clip_steps_test.cpp
    tests/afp_frame_tags_test.cpp
    tests/support/afp_timeline.cpp
    tests/approach_test.cpp
    tests/carried_request_test.cpp
    tests/config_test.cpp
    tests/cue_repeats_test.cpp
    tests/cut_rects_test.cpp
    tests/device_clock_test.cpp
    tests/display_sync_test.cpp
    tests/lane_place_test.cpp
    tests/dsound_emu_test.cpp
    tests/contact_tracker_test.cpp
    tests/key_taps_test.cpp
    tests/keypad_presses_test.cpp
    tests/millisecond_text_test.cpp
    tests/text_test.cpp
    tests/texture_sheet_test.cpp
    tests/main_screen_place_test.cpp
    tests/heads_test.cpp
    tests/letter_atlas_test.cpp
    tests/panel_files_test.cpp
    tests/knob_filter_test.cpp
    tests/glide_test.cpp
    tests/menu_poses_test.cpp
    tests/glyph_line_test.cpp
    tests/early_late_test.cpp
    tests/lobby_songs_test.cpp
    tests/ring_view_test.cpp
    tests/song_tick_test.cpp
    tests/song_watch_test.cpp
    tests/sort_dial_test.cpp
    tests/menu_ticks_test.cpp
    tests/output_pairs_test.cpp
    tests/release_feed_test.cpp
    tests/release_notes_test.cpp
    tests/release_page_test.cpp
    tests/release_version_test.cpp
    tests/song_clock_test.cpp
    tests/offset_text_test.cpp
    tests/slide_cue_test.cpp
    tests/song_position_test.cpp
    tests/list_scroll_test.cpp
    tests/fast_slow_options_test.cpp
    tests/near_timing_test.cpp
    tests/play_offsets_test.cpp
    tests/play_offsets_follow_test.cpp
    tests/song_records_test.cpp
    tests/song_search_test.cpp
    tests/sub_screen_values_test.cpp
    tests/typed_words_test.cpp
    tests/wasapi_emu_test.cpp
    tests/placing_steps_test.cpp
    tests/drawn_counters_test.cpp
    tests/room_poses_test.cpp
    tests/saved_ranges_test.cpp
    tests/song_halves_test.cpp
    tests/tick_grid_test.cpp
    tests/remembered_test.cpp
    tests/large_jacket_test.cpp
    tests/latest_job_test.cpp
    tests/s3v_file_test.cpp
    tests/wait_queue_test.cpp
    tests/song_folder_test.cpp
    tests/song_files_test.cpp
    tests/two_dx_file_test.cpp
    tests/wave_sound_test.cpp
)
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    list(APPEND test_sources
        tests/booth_song_catalog_test.cpp
        tests/closed_screens_test.cpp
        tests/boundary_test.cpp
        tests/demo_end_test.cpp
        tests/edition_test.cpp
        tests/saved_bytes_test.cpp
        tests/frame_start_reads_test.cpp
        tests/machine_handover_test.cpp
        tests/machine_hold_test.cpp
        tests/switch_holds_test.cpp
        tests/step_holds_test.cpp
        tests/task_attaches_test.cpp
        tests/register_calls_test.cpp
        tests/relocations_test.cpp
        tests/rtti_test.cpp
        tests/resumed_tasks_test.cpp
        tests/tick_units_test.cpp
    )
endif()
add_executable(dilemma_tests ${test_sources} "${assets}")
target_include_directories(dilemma_tests PRIVATE tests)
target_link_libraries(dilemma_tests PRIVATE dilemma_core Catch2::Catch2WithMain)
include(Catch)
catch_discover_tests(dilemma_tests DISCOVERY_MODE PRE_TEST)
