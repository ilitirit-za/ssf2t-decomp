# The replays a netplay test's windows saved (ports/sdl2/replay.h), checked: in each of FOLDERS' replays folder one
# replay whose file name has NAMES (P1name_vs_P2name), watched to its end by the window (--replay, --fast) with the
# board's state hash matching the recorded one wherever it has one. Included by the window netplay tests
function(check_replays names)
	foreach(folder ${ARGN})
		file(GLOB replays ${folder}/ssf2t-decomp/ssf2t/replays/*.ssf2trp)
		list(LENGTH replays count)
		if(NOT count EQUAL 1)
			message(FATAL_ERROR "${count} replays in ${folder}, not 1")
		endif()
		if(NOT replays MATCHES "_${names}\\.ssf2trp$")
			message(FATAL_ERROR "the replay ${replays} is not named for ${names}")
		endif()
		execute_process(COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${folder} ${EMULATOR} ${WINDOW} --rom ${ROM}
			--replay ${replays} --fast RESULT_VARIABLE result ERROR_VARIABLE watched TIMEOUT 300)
		if(NOT result EQUAL 0 OR NOT watched MATCHES "hashes checked, all matched")
			string(REGEX MATCH "replay: [^\n]*" said "${watched}")
			message(FATAL_ERROR "the replay ${replays} did not play as recorded: ${said}")
		endif()
		string(REGEX MATCH "[0-9]+ frames, [0-9]+ hashes" said "${watched}")
		message(STATUS "replay ${names} in ${folder}: ${said} checked, all matched")
	endforeach()
endfunction()

# A replay's controls (main.cpp's run_replay) on FOLDER's replay: paused, 25 frames stepped back (into the stretch
# before, from its key) and 5 on, then on to its end, its hashes still all matching (the frames run again run as
# recorded); and taken over as player 2 with no countdown, played on past the replay's end
function(check_replay_controls folder)
	file(GLOB replay ${folder}/ssf2t-decomp/ssf2t/replays/*.ssf2trp)
	set(home ${folder}/controls)
	file(WRITE ${home}/ssf2t-decomp/ssf2t/settings.ini "boot=skip\nreplay_countdown=0\n")
	set(keys --key 600 Space)
	foreach(at RANGE 601 625)
		list(APPEND keys --key ${at} Left)
	endforeach()
	foreach(at RANGE 626 630)
		list(APPEND keys --key ${at} Right)
	endforeach()
	execute_process(COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${home} ${EMULATOR} ${WINDOW} --rom ${ROM}
		--replay ${replay} --fast ${keys} --key 640 Space RESULT_VARIABLE result ERROR_VARIABLE watched TIMEOUT 300)
	if(NOT result EQUAL 0 OR NOT watched MATCHES "([0-9]+) frames, [0-9]+ hashes checked, all matched")
		message(FATAL_ERROR "the replay stepped back and on did not play as recorded: ${watched}")
	endif()
	math(EXPR beyond "${CMAKE_MATCH_1} + 300")
	execute_process(COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${home} ${EMULATOR} ${WINDOW} --rom ${ROM}
		--replay ${replay} --fast --key 300 2 --frames ${beyond} RESULT_VARIABLE result ERROR_VARIABLE watched
		TIMEOUT 300)
	if(NOT result EQUAL 0 OR NOT watched MATCHES "player 2 taken over at frame 300")
		message(FATAL_ERROR "the replay was not taken over: ${watched}")
	endif()
	message(STATUS "replay controls in ${folder}: stepped back and on as recorded, taken over and played on")
endfunction()
