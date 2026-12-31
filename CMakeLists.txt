# Name:        CMakeLists.txt
# Description: Super Street Fighter II Turbo, decompiled: the game, the board's runtime, the window and netplay
# Version:     0.1.0
# Created:     07-11-2026
# Modified:    07-12-2026
cmake_minimum_required(VERSION 3.20)
project(ssf2t VERSION 0.5.0 LANGUAGES C CXX)    # (the version without git: the tags' otherwise)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# the executables in build/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build/bin)
foreach(config ${CMAKE_CONFIGURATION_TYPES})
	string(TOUPPER ${config} config)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config} ${CMAKE_SOURCE_DIR}/build/bin)
endforeach()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release)
endif()

# The program, its runtime, the window and netplay are C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The CPS2 board's model, the ROM set's reader and its cipher, the control scripts
add_library(ssf2t_runtime STATIC
	runtime/src/machine.cpp
	runtime/src/rom_set.cpp
	runtime/src/assets.cpp
	runtime/src/table_files.cpp
	runtime/src/crypt.cpp
	runtime/src/inflate.cpp
	runtime/src/script.cpp
	runtime/src/video.cpp
	runtime/src/usage.cpp
)
target_include_directories(ssf2t_runtime PUBLIC runtime/include PRIVATE runtime/src)
if(NOT MSVC)
	target_compile_options(ssf2t_runtime PRIVATE -Wall -Wextra)
endif()

# The netplay library (netplay/): the rollback engine and its interfaces (a game, a transport, a session), the
# spectator's engine, the wire protocol, UDP and an in-memory network for tests (with simulated NATs), and the
# serverless rooms: invite codes, router port mapping (PCP, NAT-PMP, UPnP-IGD), STUN, the transport that shares the
# game's socket between the room, STUN and the session, and the room itself; nothing of the game, nothing of SDL
add_library(ssf2t_netplay STATIC netplay/src/input_queue.cpp netplay/src/protocol.cpp netplay/src/rollback_session.cpp
	netplay/src/spectator_session.cpp netplay/src/memory_transport.cpp netplay/src/udp_transport.cpp
	netplay/src/mux_transport.cpp netplay/src/nat_simulation.cpp netplay/src/endpoint.cpp netplay/src/siphash.cpp
	netplay/src/invite_code.cpp netplay/src/sockets.cpp netplay/src/port_mapping.cpp netplay/src/stun.cpp
	netplay/src/discovery.cpp netplay/src/room_protocol.cpp netplay/src/room.cpp netplay/src/attachment.cpp)
target_include_directories(ssf2t_netplay PUBLIC netplay/include)
find_package(Threads REQUIRED)
target_link_libraries(ssf2t_netplay PUBLIC Threads::Threads)
if(WIN32)
	target_link_libraries(ssf2t_netplay PUBLIC ws2_32 iphlpapi)
endif()
if(NOT MSVC)
	target_compile_options(ssf2t_netplay PRIVATE -Wall -Wextra)
endif()
set(SSF2T_UNIT_TEST_LIBRARIES ssf2t_netplay ssf2t_runtime)

# The decompiled 68000 program (src/) on the board's runtime
file(GLOB_RECURSE SSF2T_GAME_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(FILTER SSF2T_GAME_SOURCES EXCLUDE REGEX "/src/sound/")    # (the sound program: its own library, below)
if(SSF2T_GAME_SOURCES)
	add_library(ssf2t_game STATIC ${SSF2T_GAME_SOURCES}
		runtime/src/game_program.cpp
		runtime/src/kernel.cpp
		runtime/src/tasks.cpp)
	target_include_directories(ssf2t_game PUBLIC src runtime/include)
	if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8)
		# (the Windows x64 tasks' switch: MASM for MSVC; GCC and Clang take it from runtime/src/tasks.cpp)
		enable_language(ASM_MASM)
		target_sources(ssf2t_game PRIVATE runtime/src/tasks_win64.asm)
	endif()
	target_link_libraries(ssf2t_game PUBLIC ssf2t_runtime)
	if(MSVC)
		target_compile_options(ssf2t_game PRIVATE /bigobj)
	else()
		# (the C reads the work RAM's values through pointers of their width: no strict aliasing)
		target_compile_options(ssf2t_game PRIVATE -fno-strict-aliasing -Wno-unused-variable -Wno-unused-but-set-variable)
	endif()
	# The decompiled sound program (src/sound/) on the game's own sound boards (runtime/include/csound.h): the timed board (runtime/src/sound_board.cpp) and the
	# sequencer (runtime/src/sound_sequencer.cpp: a tick at a time, no Z80); sound/board.h chooses
	file(GLOB SSF2T_SOUND_SOURCES CONFIGURE_DEPENDS src/sound/*.cpp)
	if(SSF2T_SOUND_SOURCES)
		add_library(ssf2t_sound STATIC ${SSF2T_SOUND_SOURCES} runtime/src/sound_board.cpp
			runtime/src/sound_sequencer.cpp runtime/src/sound_select.cpp
			runtime/src/game_state.cpp runtime/src/game_runner.cpp)    # (save states and frame-at-a-time running: rollback)
		# the game as the netplay library's netplay::game
		add_library(ssf2t_netplay_game STATIC runtime/src/netplay_game.cpp)
		target_link_libraries(ssf2t_netplay_game PUBLIC ssf2t_sound ssf2t_netplay)
		target_include_directories(ssf2t_sound PUBLIC src runtime/include)
		target_link_libraries(ssf2t_sound PUBLIC ssf2t_game)
		if(NOT MSVC)
			target_compile_options(ssf2t_sound PRIVATE -fno-strict-aliasing -Wno-unused-variable
				-Wno-unused-but-set-variable -Wno-unused-parameter)
		endif()
		# development checkers: the program with the decompiled sound program on the timed board, its state hashes
		# a frame ...
		add_executable(ssf2t_game_headless_sound runtime/src/headless.cpp)
		target_link_libraries(ssf2t_game_headless_sound PRIVATE ssf2t_sound ssf2t_game)
		target_compile_definitions(ssf2t_game_headless_sound PRIVATE SSF2T_SOUND_BOARD=SOUND_TIMED_BOARD)
		# ... and on the sequencer
		# the game as something to train against (runtime/src/env.cpp): no window, no sound of its own
		add_executable(ssf2t_env runtime/src/env.cpp)
		target_include_directories(ssf2t_env PRIVATE ports/sdl2)
		target_link_libraries(ssf2t_env PRIVATE ssf2t_sound ssf2t_game)
		target_compile_definitions(ssf2t_env PRIVATE SSF2T_SOUND_BOARD=SOUND_SEQUENCER)
		add_executable(ssf2t_game_headless_sequencer runtime/src/headless.cpp)
		target_link_libraries(ssf2t_game_headless_sequencer PRIVATE ssf2t_sound ssf2t_game)
		target_compile_definitions(ssf2t_game_headless_sequencer PRIVATE SSF2T_SOUND_BOARD=SOUND_SEQUENCER)
	endif()
endif()

# The asset extractor (game/assets.h): the game's data from the player's ROM set into the files the game runs from
add_executable(ssf2t_extract runtime/src/extract.cpp)

# what is in a Shadow model (the Shadow's learning, ports/sdl2/shadow_model.h)
add_executable(shadow_dump tools/shadow_dump.cpp ports/sdl2/shadow_model.cpp)
target_include_directories(shadow_dump PRIVATE ports/sdl2)
set_target_properties(shadow_dump PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
target_link_libraries(ssf2t_extract PRIVATE ssf2t_runtime)

# The game in a window (ports/sdl2): the decompiled program, its own picture (runtime/src/video.cpp) and the
# decompiled sound program. SDL2 from the system; the options screen's letters (Kenney Mini, CC0) and the window's
# icon (ports/sdl2/icon) beside the executable
find_package(SDL2 CONFIG QUIET)
# (the AI Ryu the browser's series fights, by its name: ports/web/neural/NAME.nrl; the sample unless told)
set(SSF2T_WEB_MODEL_NAME "ryu-ryu-sample-ai" CACHE STRING "the AI Ryu model the web build fights, by its name")
if(SDL2_FOUND AND TARGET ssf2t_sound)
	add_executable(ssf2t WIN32
		ports/sdl2/main.cpp
		ports/sdl2/controls.cpp
		ports/sdl2/display.cpp
		ports/sdl2/letters.cpp
		ports/sdl2/match_rules.cpp
		ports/sdl2/modes.cpp
		ports/sdl2/netplay_menu.cpp
		ports/sdl2/netplay_room.cpp
		ports/sdl2/options.cpp
		ports/sdl2/settings.cpp
		ports/sdl2/training.cpp
		ports/sdl2/colours.cpp
		ports/sdl2/colour_editor.cpp
		ports/sdl2/dsp_editor.cpp
		ports/sdl2/character_art.cpp
		ports/sdl2/palette_choice.cpp
		ports/sdl2/akuma_choice.cpp
		ports/sdl2/akuma_place.cpp
		ports/sdl2/soundtrack.cpp
		ports/sdl2/update_check.cpp
		ports/sdl2/shadow.cpp
		ports/sdl2/shadow_battle.cpp
		ports/sdl2/shadow_model.cpp
		ports/sdl2/neural.cpp
		ports/sdl2/sound_watch.cpp
		ports/sdl2/music_stream.cpp
		ports/sdl2/music_decoders.c
		ports/sdl2/replay.cpp
		ports/sdl2/replay_menu.cpp
		ports/sdl2/select_colours.cpp
		ports/sdl2/training_aids.cpp
		ports/sdl2/moves.cpp)
	# the version and build number in the title and on the attract screen (cmake/build_info.cmake): from git at each
	# build, its header written only when they change
	add_custom_target(ssf2t_build_info
		COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DOUT=${CMAKE_BINARY_DIR}/generated/build_info.h
			-DFALLBACK=${PROJECT_VERSION} -P ${CMAKE_SOURCE_DIR}/cmake/build_info.cmake
		BYPRODUCTS ${CMAKE_BINARY_DIR}/generated/build_info.h VERBATIM)
	add_dependencies(ssf2t ssf2t_build_info)
	target_include_directories(ssf2t PRIVATE ${CMAKE_BINARY_DIR}/generated)
	# the display's Vulkan backend where the build finds a shader compiler, glslc (ports/sdl2/display_vulkan.cpp, its
	# shaders compiled to SPIR-V into the build), SDL's renderer alone otherwise. Vulkan is not linked: its headers are
	# ports/sdl2/third_party/vulkan-headers, and its functions are looked up as the window opens, so a machine without
	# Vulkan runs the window on SDL's renderer
	find_program(SSF2T_GLSLC glslc HINTS $ENV{VULKAN_SDK}/bin $ENV{VULKAN_SDK}/Bin)
	if(SSF2T_GLSLC)
		set(shader_outputs "")
		foreach(shader game.vert game.frag overlay.vert overlay.frag)
			add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/shaders/${shader}.inc
				COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders
				COMMAND ${SSF2T_GLSLC} -mfmt=c ${CMAKE_SOURCE_DIR}/ports/sdl2/shaders/${shader}
					-o ${CMAKE_BINARY_DIR}/shaders/${shader}.inc
				DEPENDS ${CMAKE_SOURCE_DIR}/ports/sdl2/shaders/${shader} VERBATIM)
			list(APPEND shader_outputs ${CMAKE_BINARY_DIR}/shaders/${shader}.inc)
		endforeach()
		target_sources(ssf2t PRIVATE ports/sdl2/display_vulkan.cpp ${shader_outputs})
		if(NOT MSVC)
			# (Vulkan's structures initialised as { sType }, the rest zero: valid, and -Wextra would list every one)
			set_source_files_properties(ports/sdl2/display_vulkan.cpp PROPERTIES COMPILE_OPTIONS
				-Wno-missing-field-initializers)
		endif()
		target_include_directories(ssf2t PRIVATE ${CMAKE_BINARY_DIR}/shaders)
		target_include_directories(ssf2t SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/ports/sdl2/third_party/vulkan-headers/include)
	else()
		target_sources(ssf2t PRIVATE ports/sdl2/display_vulkan_none.cpp)
	endif()
	set(SSF2T_SDL2 SDL2::SDL2)
	if(WIN32 AND NOT MSVC AND TARGET SDL2::SDL2-static)
		# (MinGW: SDL linked in, so the executable needs nothing beside it but font.bmp, icons.bmp and ssf2t.bmp)
		set(SSF2T_SDL2 SDL2::SDL2-static)
	endif()
	if(TARGET SDL2::SDL2main)
		list(APPEND SSF2T_SDL2 SDL2::SDL2main)
	endif()
	# The sound is the decompiled sound program (src/sound), on the board the settings choose (the sequencer or the
	# timed board); the picture is the game's own (runtime/src/video.cpp)
	target_link_libraries(ssf2t PRIVATE ssf2t_netplay_game ssf2t_sound ssf2t_game ${SSF2T_SDL2})
	# what of the graphics and the samples the browser's series reads (tools/web_usage.cpp, for its trimmed data):
	# the browser's series played natively, its frames drawn and its sound mixed
	add_executable(ssf2t_web_usage tools/web_usage.cpp ports/web/web_series.cpp
		ports/sdl2/neural.cpp ports/sdl2/match_rules.cpp ports/sdl2/replay.cpp)
	target_include_directories(ssf2t_web_usage PRIVATE ports/sdl2 ports/web ${CMAKE_BINARY_DIR}/generated)
	add_dependencies(ssf2t_web_usage ssf2t_build_info)
	target_compile_definitions(ssf2t_web_usage PRIVATE SSF2T_WEB_MODEL_NAME="${SSF2T_WEB_MODEL_NAME}")
	target_link_libraries(ssf2t_web_usage PRIVATE ssf2t_sound ssf2t_game ${SSF2T_SDL2})
	set_target_properties(ssf2t_web_usage PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
	# a browser series' replay checked by playing it again (tools/replay_check.cpp): the series anew from its seed
	add_executable(ssf2t_replay_check tools/replay_check.cpp ports/web/web_series.cpp
		ports/sdl2/neural.cpp ports/sdl2/match_rules.cpp ports/sdl2/replay.cpp)
	target_include_directories(ssf2t_replay_check PRIVATE ports/sdl2 ports/web ${CMAKE_BINARY_DIR}/generated)
	add_dependencies(ssf2t_replay_check ssf2t_build_info)
	target_compile_definitions(ssf2t_replay_check PRIVATE SSF2T_WEB_MODEL_NAME="${SSF2T_WEB_MODEL_NAME}")
	target_link_libraries(ssf2t_replay_check PRIVATE ssf2t_sound ssf2t_game ${SSF2T_SDL2})
	set_target_properties(ssf2t_replay_check PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
	target_compile_definitions(ssf2t PRIVATE SSF2T_SOUND_BOARDS)
	set_target_properties(ssf2t PROPERTIES LINKER_LANGUAGE CXX)
	if(NOT MSVC)
		target_compile_options(ssf2t PRIVATE -Wall -Wextra)
	endif()
	if(WIN32)
		# the executable's own icon, what Explorer and the task bar show (ports/sdl2/icon/ssf2t.rc, built by MSVC's
		# rc or MinGW's windres; SDL gives the first icon of the resources to the window as well)
		enable_language(RC)
		target_sources(ssf2t PRIVATE ports/sdl2/icon/ssf2t.rc)
		# (the check for updates' HTTPS: WinHTTP, Windows' own)
		target_link_libraries(ssf2t PRIVATE winhttp)
	endif()
	# (the audio decoders, as they are upstream: ports/sdl2/third_party; their warnings are not this project's)
	set_source_files_properties(ports/sdl2/music_decoders.c PROPERTIES COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>")
	add_custom_command(TARGET ssf2t POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/ports/sdl2/font/font.bmp
			${CMAKE_SOURCE_DIR}/ports/sdl2/icons/icons.bmp ${CMAKE_SOURCE_DIR}/ports/sdl2/icon/ssf2t.bmp
			$<TARGET_FILE_DIR:ssf2t>)
elseif(NOT SDL2_FOUND)
	message(STATUS "No SDL2: no window (ssf2t)")
endif()

# The QSound song player (tools/qsf_player.cpp): a song from the ROM set, or a song pack from
# tools/audio_to_qsound.py, through the game's sound program and the QSound chip. SDL2 plays it where the
# build has it; without SDL2 it writes WAV files only
if(TARGET ssf2t_sound)
	add_executable(qsf_player tools/qsf_player.cpp)
	target_link_libraries(qsf_player PRIVATE ssf2t_sound ssf2t_game)
	if(SDL2_FOUND)
		target_link_libraries(qsf_player PRIVATE SDL2::SDL2)
		target_compile_definitions(qsf_player PRIVATE SSF2T_PLAYER_SDL2=1)
	endif()
	if(NOT MSVC)
		target_compile_options(qsf_player PRIVATE -Wall -Wextra)
	endif()
endif()

# The browser game (ports/web): the game's core and the Neural Ryu on the browser's canvas and audio device. It
# runs on Emscripten's Asyncify fibers (the 68000 tasks), a 2D canvas for the game's software frame, and HTML for
# the start, controls and replay cards.
if(EMSCRIPTEN)
	set(SSF2T_WEB_ASSETS_DIR "${CMAKE_SOURCE_DIR}/assets" CACHE PATH "the game's extracted assets for the web build")
	# (a model's name: the day it was trained, its matchup (its own character, then the one it was trained against)
	#  its kind of network (side, film or core) and its number that day,
	#  yyMMdd.own-opponent.kind.vN, or yyMMdd.own-opponent.vN before the kinds were named; the file ports/web/neural/NAME.nrl:
	#  SSF2T_WEB_MODEL_NAME, set ahead of the native targets)
	set(SSF2T_WEB_NEURAL_MODEL "${CMAKE_SOURCE_DIR}/ports/web/neural/${SSF2T_WEB_MODEL_NAME}.nrl" CACHE FILEPATH "the AI Ryu model's file")
	# One preload of the virtual root: the assets and the selected network together. CMake keeps one
	# --preload-file flag; two would be passed as one argument and only the first would be used.
	set(SSF2T_WEB_ROOT "${CMAKE_BINARY_DIR}/webroot" CACHE PATH "the files the web build preloads")
	if(NOT EXISTS "${SSF2T_WEB_ASSETS_DIR}")
		message(FATAL_ERROR "SSF2T_WEB_ASSETS_DIR (${SSF2T_WEB_ASSETS_DIR}) is not there: extract the ROM set with ssf2t_extract")
	endif()
	if(NOT EXISTS "${SSF2T_WEB_NEURAL_MODEL}")
		message(FATAL_ERROR "SSF2T_WEB_NEURAL_MODEL (${SSF2T_WEB_NEURAL_MODEL}) is not there")
	endif()
	file(MAKE_DIRECTORY "${SSF2T_WEB_ROOT}/assets" "${SSF2T_WEB_ROOT}/neural")
	file(COPY "${SSF2T_WEB_ASSETS_DIR}/" DESTINATION "${SSF2T_WEB_ROOT}/assets")
	file(REMOVE_RECURSE "${SSF2T_WEB_ROOT}/neural")
	file(MAKE_DIRECTORY "${SSF2T_WEB_ROOT}/neural")
	configure_file("${SSF2T_WEB_NEURAL_MODEL}" "${SSF2T_WEB_ROOT}/neural/${SSF2T_WEB_MODEL_NAME}.nrl" COPYONLY)
	# The browser game: the series core, the network and the replay, with the browser's own Canvas2D/audio loop.
	# No SDL window and no Vulkan; the board's software frame is copied to a 2D canvas in app.js.
	set(SSF2T_WEB_DIR "${CMAKE_BINARY_DIR}/web" CACHE PATH "where the browser game is written")
	file(MAKE_DIRECTORY "${SSF2T_WEB_DIR}")
	add_executable(ssf2t_web ports/web/main.cpp ports/web/web_series.cpp
		ports/sdl2/neural.cpp ports/sdl2/match_rules.cpp ports/sdl2/replay.cpp ports/sdl2/sound_watch.cpp)
	target_include_directories(ssf2t_web PRIVATE ports/sdl2 ${CMAKE_BINARY_DIR}/generated)
	target_compile_definitions(ssf2t_web PRIVATE SSF2T_WEB_MODEL_NAME="${SSF2T_WEB_MODEL_NAME}")
	# the version, build number and date on the start screen (cmake/build_info.cmake's build_info.js), and where the
	# page sends each series' replay (tools/replay-upload's Worker; none: not sent)
	set(SSF2T_WEB_UPLOAD_URL "" CACHE STRING "the replay upload address, as https://.../upload (empty: replays are not sent)")
	add_custom_target(ssf2t_web_build_info
		COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DOUT=${CMAKE_BINARY_DIR}/generated/build_info.h
			-DFALLBACK=${PROJECT_VERSION} -DJS=${SSF2T_WEB_DIR}/build_info.js -DUPLOAD_URL=${SSF2T_WEB_UPLOAD_URL}
			-DMODEL=${SSF2T_WEB_MODEL_NAME}
			-P ${CMAKE_SOURCE_DIR}/cmake/build_info.cmake
		BYPRODUCTS ${SSF2T_WEB_DIR}/build_info.js VERBATIM)
	add_dependencies(ssf2t_web ssf2t_web_build_info)
	target_link_libraries(ssf2t_web PRIVATE ssf2t_sound ssf2t_game ssf2t_runtime)
	set_target_properties(ssf2t_web PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${SSF2T_WEB_DIR}")
	target_compile_options(ssf2t_web PRIVATE -O2 -sUSE_SDL=2)
	target_link_options(ssf2t_web PRIVATE
		-sUSE_SDL=2
		-sASYNCIFY=1
		-sASYNCIFY_STACK_SIZE=1048576
		-sALLOW_MEMORY_GROWTH=1
		-sINITIAL_MEMORY=268435456
		-sMAXIMUM_MEMORY=2147483648
		-sSTACK_SIZE=8388608
		-sENVIRONMENT=web
		-sFORCE_FILESYSTEM=1
		-sASSERTIONS=1
		-sINCOMING_MODULE_JS_API=canvas,onRuntimeInitialized
		-sEXPORTED_FUNCTIONS=_main,_web_timer,_web_phase,_web_wins,_web_winner,_web_error_text,_web_start,_web_replay_size,_web_replay_ptr,_web_replay_name,_web_stage,_web_font,_web_rounds,_web_series_ms,_web_set_player_name,_web_set_music,_web_set_player_id,_web_set_paused,_web_quit
		-sEXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,HEAPU8,HEAPU32
		--preload-file "${SSF2T_WEB_ROOT}@/")
	# (the data package is not compressed by the build: the web server gzips it (or it is gzipped ahead of time), and the
	#  zeros of the browser's trimmed data, tools/web_assets.py's, come to almost nothing)
	add_custom_command(TARGET ssf2t_web POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			${CMAKE_SOURCE_DIR}/ports/web/index.html
			${CMAKE_SOURCE_DIR}/ports/web/letters.js
			${CMAKE_SOURCE_DIR}/ports/web/flags.js
			${CMAKE_SOURCE_DIR}/ports/web/flags.json
			${CMAKE_SOURCE_DIR}/ports/web/flags.webp
			${CMAKE_SOURCE_DIR}/ports/web/app.js
			${CMAKE_SOURCE_DIR}/ports/web/style.css
			$<TARGET_FILE_DIR:ssf2t_web>)
endif()

# The Shadow (ports/sdl2/shadow.h) in the training environment, so that what is learnt there can be set against
# it: the Shadow itself, what it keeps and reads, and the little it asks of the window (tools/shadow_env_shim.cpp)
if(SDL2_FOUND AND TARGET ssf2t_env)
	target_sources(ssf2t_env PRIVATE
		ports/sdl2/shadow.cpp
		ports/sdl2/shadow_model.cpp
		ports/sdl2/moves.cpp
		ports/sdl2/settings.cpp
		ports/sdl2/neural.cpp
		tools/shadow_env_shim.cpp)
	target_link_libraries(ssf2t_env PRIVATE SDL2::SDL2)
	target_compile_definitions(ssf2t_env PRIVATE SSF2T_ENV_SHADOW)
endif()

# Installing it (cmake --install build): the game and the extractor, the files the game looks for beside itself, and
# on the desktops that read them the launcher and the application's icon (the launcher's Icon=ssf2t and its
# StartupWMClass are the executable's name, which is what SDL gives the window)
if(TARGET ssf2t)
	include(GNUInstallDirs)
	install(TARGETS ssf2t ssf2t_extract qsf_player RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
	install(FILES ports/sdl2/font/font.bmp ports/sdl2/icons/icons.bmp ports/sdl2/icon/ssf2t.bmp
		DESTINATION ${CMAKE_INSTALL_BINDIR})
	if(UNIX AND NOT APPLE)
		install(FILES ports/sdl2/icon/ssf2t.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
		foreach(size 16 32 48 64 128 256)
			install(FILES ports/sdl2/icon/hicolor/${size}.png RENAME ssf2t.png
				DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps)
		endforeach()
		install(FILES ports/sdl2/icon/ssf2t-logo-ii-512px.png RENAME ssf2t.png
			DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/512x512/apps)
	endif()
endif()



# The tests (tests/): unit tests that need nothing but themselves, and integration tests that run the game (they need
# the ROM set in rom/, or SSF2T_TEST_ROM); ctest --test-dir build/... runs them
option(SSF2T_TESTS "Build the tests" ON)
if(SSF2T_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()
