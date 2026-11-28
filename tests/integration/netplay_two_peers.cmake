# Two netplay peers of the game over UDP on this machine (PEER, two processes at once: CMake runs a pipeline's
# commands together), on a network made bad as asked, and the game run alone on the same inputs: every frame's state
# must be the same in all three
file(MAKE_DIRECTORY ${OUT})
set(common --rom ${ROM} --script ${SCRIPT} --frames ${FRAMES} --delay ${DELAY} --latency ${LATENCY} --jitter ${JITTER}
	--loss ${LOSS} --duplicate ${DUPLICATE} --timeout 300)
execute_process(
	COMMAND ${EMULATOR} ${PEER} ${common} --player 0 --port ${PORT0} --peer 127.0.0.1:${PORT1} --log ${OUT}/peer0.txt
	COMMAND ${EMULATOR} ${PEER} ${common} --player 1 --port ${PORT1} --peer 127.0.0.1:${PORT0} --log ${OUT}/peer1.txt
	RESULTS_VARIABLE results OUTPUT_VARIABLE output ERROR_VARIABLE errors)
message(STATUS "${output}${errors}")
foreach(result ${results})
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "a peer failed: ${results}")
	endif()
endforeach()
execute_process(COMMAND ${EMULATOR} ${PEER} --rom ${ROM} --script ${SCRIPT} --frames ${FRAMES} --delay ${DELAY} --reference
	--log ${OUT}/reference.txt RESULT_VARIABLE result OUTPUT_QUIET)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "the reference run failed")
endif()
foreach(side peer0 peer1)
	file(STRINGS ${OUT}/${side}.txt got)
	file(STRINGS ${OUT}/reference.txt expected)
	list(TRANSFORM got REPLACE "\r$" "")
	list(TRANSFORM expected REPLACE "\r$" "")
	if(NOT got STREQUAL expected)
		list(LENGTH got count)
		math(EXPR last "${count} - 1")
		foreach(index RANGE 0 ${last})
			list(GET got ${index} a)
			list(GET expected ${index} b)
			if(NOT a STREQUAL b)
				message(FATAL_ERROR "${side} differs from the game run alone first at '${a}' (alone '${b}')")
			endif()
		endforeach()
	endif()
endforeach()
message(STATUS "both peers and the game run alone agree on every frame")
