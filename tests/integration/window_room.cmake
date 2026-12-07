# Three windows (offscreen, SDL_VIDEODRIVER=offscreen) in a netplay room on this machine, each with its own settings
# folder: a host, a player who joins with the host's invite code (written to a file, --code-file) and a spectator who
# joins with it too. The host holds the matches until all three are in; one match is played to its end (the test aid
# --room-test-fight: both players choose, player 1 walks in punching, player 2's life is put at its last point now and
# then), the winner decided from the game (a player at two rounds in the result) and reported; then the host ends the
# room and every window quits. The game's picture at the same frame of the match must be the same on all three (its
# hash), and every window must have seen the same winner; the players' replays must play back as the match was played
file(REMOVE_RECURSE ${OUT})
file(MAKE_DIRECTORY ${OUT}/host ${OUT}/player ${OUT}/spectator)
set(ENV{SDL_VIDEODRIVER} offscreen)
set(ENV{SDL_AUDIODRIVER} dummy)
math(EXPR PORT1 "${PORT} + 1")
math(EXPR PORT2 "${PORT} + 2")
set(common --rom ${ROM} --room-local --no-stun --no-port-mapping --code-file ${OUT}/code.txt --room-matches 1
	--room-test-fight --picture-hash 900)
execute_process(
	COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${OUT}/host ${EMULATOR} ${WINDOW} ${common} --host-room --name Ryu
		--room-port ${PORT} --wait-members 3
	COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${OUT}/player ${EMULATOR} ${WINDOW} ${common} --join-code - --name Ken
		--room-port ${PORT1}
	COMMAND ${CMAKE_COMMAND} -E env XDG_DATA_HOME=${OUT}/spectator ${EMULATOR} ${WINDOW} ${common} --join-code -
		--spectate --name Guile --room-port ${PORT2}
	RESULTS_VARIABLE results ERROR_VARIABLE errors TIMEOUT 400)
message(STATUS "${errors}")
foreach(result ${results})
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "a window failed: ${results}")
	endif()
endforeach()
string(REGEX MATCHALL "picture at 900 [0-9a-f]+" pictures "${errors}")
list(LENGTH pictures count)
if(NOT count EQUAL 3)
	message(FATAL_ERROR "${count} windows got to frame 900 of the match, not 3 (the players and the spectator)")
endif()
list(REMOVE_DUPLICATES pictures)
list(LENGTH pictures different)
if(NOT different EQUAL 1)
	message(FATAL_ERROR "the windows show different pictures at frame 900: ${pictures}")
endif()
string(REGEX MATCHALL "match 1 decided at frame [0-9]+: side [12] wins" decided "${errors}")
list(LENGTH decided players)
list(REMOVE_DUPLICATES decided)
list(LENGTH decided agreeing)
if(NOT players EQUAL 2 OR NOT agreeing EQUAL 1)
	message(FATAL_ERROR "the two players did not both decide the match, the same way: ${decided}")
endif()
string(REGEX MATCHALL "match 1 ended: [^\n]*\\(winner Ryu\\)" ended "${errors}")
list(LENGTH ended told)
if(NOT told EQUAL 3)
	message(FATAL_ERROR "not every window was told the host (player 1, its fight's winner) won match 1")
endif()
string(REGEX MATCHALL "match 1 watched to its end" watched "${errors}")
if(NOT watched)
	message(FATAL_ERROR "the spectator did not watch the match to its end")
endif()
string(FIND "${errors}" "out of step" desync)
if(NOT desync EQUAL -1)
	message(FATAL_ERROR "the windows went out of step")
endif()
message(STATUS "three windows (host, player, spectator) show the same picture; the match's winner agreed")
# the two players kept the match as a replay, named for both, that plays as it was played
include(${CMAKE_CURRENT_LIST_DIR}/check_replays.cmake)
check_replays(Ryu_vs_Ken ${OUT}/host ${OUT}/player)
