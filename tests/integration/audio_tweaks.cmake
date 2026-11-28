# The window's changes to the chip's mixing (game/audio_tweaks.h): the headless checker (PLAIN) runs one script
# twice, as the board's own and with the mixing changed (every voice centred, the FIR off). What the game can hear
# must not change: the state hash of every frame, and the sound program's own state (the RAM it shares with the
# 68000, its bank), have to be the same in both runs, so that nothing of this can reach a match or a netplay peer.
# The chip's samples have to differ, in at least CHANGED of the frames, or the mixing did nothing at all.
file(MAKE_DIRECTORY ${OUT})
foreach(run plain tweaked)
	set(extra "")
	if(run STREQUAL "tweaked")
		set(extra --dsp-pan-width 0 --dsp-filter-off)
	endif()
	execute_process(COMMAND ${EMULATOR} ${PLAIN} --rom ${ROM} --script ${SCRIPT} --frames ${FRAMES}
		--hashes ${OUT}/${run}-state.txt --sound-hashes ${OUT}/${run}-sound.txt ${extra}
		RESULT_VARIABLE result OUTPUT_QUIET)
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "the ${run} run failed: ${result}")
	endif()
endforeach()

file(READ ${OUT}/plain-state.txt plain_state)
file(READ ${OUT}/tweaked-state.txt tweaked_state)
if(NOT plain_state STREQUAL tweaked_state)
	message(FATAL_ERROR "the game's state is not the same with the mixing changed")
endif()

# the sound hashes are "FRAME SAMPLES STATE" a frame
file(STRINGS ${OUT}/plain-sound.txt plain_sound)
file(STRINGS ${OUT}/tweaked-sound.txt tweaked_sound)
list(TRANSFORM plain_sound REPLACE "\r$" "")
list(TRANSFORM tweaked_sound REPLACE "\r$" "")
list(LENGTH plain_sound count)
math(EXPR last "${count} - 1")
set(changed 0)
foreach(index RANGE ${last})
	list(GET plain_sound ${index} was)
	list(GET tweaked_sound ${index} now)
	string(REGEX REPLACE "^[0-9]+ ([0-9a-f]+) ([0-9a-f]+)$" "\\1" was_samples "${was}")
	string(REGEX REPLACE "^[0-9]+ ([0-9a-f]+) ([0-9a-f]+)$" "\\1" now_samples "${now}")
	string(REGEX REPLACE "^[0-9]+ ([0-9a-f]+) ([0-9a-f]+)$" "\\2" was_state "${was}")
	string(REGEX REPLACE "^[0-9]+ ([0-9a-f]+) ([0-9a-f]+)$" "\\2" now_state "${now}")
	if(NOT was_state STREQUAL now_state)
		message(FATAL_ERROR "the sound program's own state differs at frame ${index}")
	endif()
	if(NOT was_samples STREQUAL now_samples)
		math(EXPR changed "${changed} + 1")
	endif()
endforeach()
message(STATUS "the game's state and the sound program's are the same over ${count} frames; the chip's samples"
	" differ in ${changed} of them")
if(changed LESS ${CHANGED})
	message(FATAL_ERROR "under ${CHANGED} frames of samples changed: the mixing did nothing")
endif()
