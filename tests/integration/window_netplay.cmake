# Two windows (offscreen, SDL_VIDEODRIVER=offscreen) in a netplay match on this machine, host and guest, each with its
# own settings folder: the game's picture at the same frame of the match must be the same on both (its hash: the
# windows themselves may differ in size); each keeps the match as a replay, which must play back as it was played
file(REMOVE_RECURSE ${OUT})
file(MAKE_DIRECTORY ${OUT}/host ${OUT}/guest)
set(ENV{SDL_VIDEODRIVER} offscreen)
set(ENV{SDL_AUDIODRIVER} dummy)
execute_process(
	COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${OUT}/host ${EMULATOR} ${WINDOW} --rom ${ROM} --host ${PORT} --frames 900
		--picture-hash 800
	COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${OUT}/guest ${EMULATOR} ${WINDOW} --rom ${ROM} --join 127.0.0.1:${PORT}
		--frames 900 --picture-hash 800
	RESULTS_VARIABLE results ERROR_VARIABLE errors TIMEOUT 240)
message(STATUS "${errors}")
string(REGEX MATCHALL "picture at 800 [0-9a-f]+" pictures "${errors}")
list(LENGTH pictures count)
if(NOT count EQUAL 2)
	message(FATAL_ERROR "a window did not get to frame 800 of the match: ${results}")
endif()
list(GET pictures 0 first)
list(GET pictures 1 second)
if(NOT first STREQUAL second)
	message(FATAL_ERROR "the host and the guest show different pictures at frame 800: ${first} / ${second}")
endif()
# (both at the players' own character choice: both in, no attract demo)
string(REGEX MATCHALL "the match starts with players in play 3, demo 0, select 2" starts "${errors}")
list(LENGTH starts started)
if(NOT started EQUAL 2)
	message(FATAL_ERROR "a window did not start the match on the players' character choice")
endif()
string(FIND "${errors}" "out of step" desync)
if(NOT desync EQUAL -1)
	message(FATAL_ERROR "the windows went out of step")
endif()
message(STATUS "both windows show the same picture")
# and each kept the match as a replay (no names given: P1 and P2) that plays as it was played
include(${CMAKE_CURRENT_LIST_DIR}/check_replays.cmake)
check_replays(P1_vs_P2 ${OUT}/host ${OUT}/guest)
check_replay_controls(${OUT}/host)
