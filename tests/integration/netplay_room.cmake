# A netplay room of the game on this machine (PEER, netplay_room_peer, four processes at once: CMake runs a pipeline's
# commands together): a host, two members who play and one who only spectates; the host holds the queue until all
# four are in, then ROUNDS winner-stays matches of FRAMES frames are played, everyone not playing spectating. Every
# match, as each player and each spectator saw it, must be the game run alone on the same inputs (netplay_peer
# --reference), frame by frame
file(REMOVE_RECURSE ${OUT})
file(MAKE_DIRECTORY ${OUT})
math(EXPR PORT1 "${PORT} + 1")
math(EXPR PORT2 "${PORT} + 2")
math(EXPR PORT3 "${PORT} + 3")
set(common --rom ${ROM} --script ${SCRIPT} --frames ${FRAMES} --delay ${DELAY} --out ${OUT} --code-file ${OUT}/code.txt
	--local --no-stun --no-port-mapping --timeout 400)
execute_process(
	COMMAND ${EMULATOR} ${PEER} ${common} --name host --host-room --rounds ${ROUNDS} --wait-members 4 --port ${PORT}
	COMMAND ${EMULATOR} ${PEER} ${common} --name ken --join-code - --port ${PORT1}
	COMMAND ${EMULATOR} ${PEER} ${common} --name guile --join-code - --port ${PORT2}
	COMMAND ${EMULATOR} ${PEER} ${common} --name watcher --join-code - --spectate --port ${PORT3}
	RESULTS_VARIABLE results OUTPUT_VARIABLE output ERROR_VARIABLE errors)
message(STATUS "${output}${errors}")
foreach(result ${results})
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "a room peer failed: ${results}")
	endif()
endforeach()
execute_process(COMMAND ${EMULATOR} ${REFERENCE} --rom ${ROM} --script ${SCRIPT} --frames ${FRAMES} --delay ${DELAY}
	--reference --log ${OUT}/reference.txt RESULT_VARIABLE result OUTPUT_QUIET)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "the reference run failed")
endif()
file(STRINGS ${OUT}/reference.txt expected)
list(TRANSFORM expected REPLACE "\r$" "")
file(GLOB players ${OUT}/*_player.txt)
file(GLOB spectators ${OUT}/*_spectator.txt)
file(GLOB watcher_logs ${OUT}/watcher_*.txt)
list(LENGTH players player_count)
list(LENGTH spectators spectator_count)
list(LENGTH watcher_logs watcher_count)
math(EXPR expected_players "${ROUNDS} * 2")
if(NOT player_count EQUAL expected_players)
	message(FATAL_ERROR "${player_count} players' logs, not ${expected_players}")
endif()
# (every match watched by the two not playing it: the spectator and the one waiting its turn)
if(NOT spectator_count EQUAL expected_players OR NOT watcher_count EQUAL ROUNDS)
	message(FATAL_ERROR "${spectator_count} spectators' logs (the spectator's ${watcher_count}): every match should "
		"have two")
endif()
foreach(log ${players} ${spectators})
	file(STRINGS ${log} got)
	list(TRANSFORM got REPLACE "\r$" "")
	if(NOT got STREQUAL expected)
		list(LENGTH got count)
		math(EXPR last "${count} - 1")
		foreach(index RANGE 0 ${last})
			list(GET got ${index} a)
			list(GET expected ${index} b)
			if(NOT a STREQUAL b)
				message(FATAL_ERROR "${log} differs from the game run alone first at '${a}' (alone '${b}')")
			endif()
		endforeach()
	endif()
endforeach()
message(STATUS "${ROUNDS} matches: every player's and spectator's frames agree with the game run alone")
