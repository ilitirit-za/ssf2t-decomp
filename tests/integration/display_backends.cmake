# The window's two display backends (ports/sdl2/display.h) against each other: the same frames, the game pass nearest at
# exactly twice the frame's size and the title's menu over it, from SDL's renderer and from Vulkan with no surface
# (SSF2T_VULKAN_HEADLESS), must be the same pixels. Skipped (77) where Vulkan does not open.
# -DWINDOW=... -DROM=... -DOUT=...
file(REMOVE_RECURSE ${OUT})
foreach(backend sdl vulkan)
	file(MAKE_DIRECTORY ${OUT}/${backend}/data/ssf2t-decomp/ssf2t)
	file(WRITE ${OUT}/${backend}/data/ssf2t-decomp/ssf2t/settings.ini
		"width=768\nheight=448\naspect=pixels\nrenderer=${backend}\nshader=nearest\n")
	set(environment SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy XDG_DATA_HOME=${OUT}/${backend}/data)
	if(backend STREQUAL "vulkan")
		list(APPEND environment SSF2T_VULKAN_HEADLESS=1)
	endif()
	execute_process(COMMAND ${CMAKE_COMMAND} -E env ${environment} ${WINDOW} --rom ${ROM} --fast --frames 1700
		--screenshot 300 ${OUT}/${backend}/a.bmp --screenshot 1100 ${OUT}/${backend}/b.bmp
		--screenshot 1600 ${OUT}/${backend}/c.bmp
		RESULT_VARIABLE result ERROR_VARIABLE log OUTPUT_QUIET)
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "the window (${backend}) failed: ${log}")
	endif()
	if(backend STREQUAL "vulkan" AND NOT log MATCHES "display: Vulkan")
		message("Vulkan does not open here: skipped")
		return()
	endif()
endforeach()
foreach(shot a b c)
	execute_process(COMMAND ${CMAKE_COMMAND} -E compare_files ${OUT}/sdl/${shot}.bmp ${OUT}/vulkan/${shot}.bmp
		RESULT_VARIABLE different)
	if(different)
		message(FATAL_ERROR "screenshot ${shot}: SDL's renderer and Vulkan differ")
	endif()
endforeach()
message("SDL's renderer and Vulkan: the same pixels in all three screenshots")
