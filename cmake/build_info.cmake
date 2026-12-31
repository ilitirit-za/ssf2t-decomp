# Name:        build_info.cmake
# Description: the window's version and build number (ports/sdl2/build_info.h's), from git, written into OUT only
#              when they change (so a build without a new commit compiles nothing again)
# Version:     0.1.0
# Created:     07-12-2026
# Modified:    28-12-2026
#
# cmake -DSOURCE=dir -DOUT=file -DFALLBACK=x.y.z [-DJS=file [-DUPLOAD_URL=url]] -P build_info.cmake. The version is the latest tag's (v0.1.0: 0.1.0),
# the build number the commits up to HEAD (so it only grows), the commit its short hash, with + after it when the
# working tree has changes not committed. Without git (a source archive): FALLBACK, build 0, commit "unknown".
set(version "${FALLBACK}")
set(build 0)
set(commit "unknown")
set(dirty "")
find_package(Git QUIET)
if(GIT_FOUND)
	execute_process(COMMAND "${GIT_EXECUTABLE}" describe --tags --abbrev=0 WORKING_DIRECTORY "${SOURCE}"
		OUTPUT_VARIABLE tag RESULT_VARIABLE tag_failed OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
	if(NOT tag_failed AND tag MATCHES "^v?([0-9]+\\.[0-9]+\\.[0-9]+)")
		set(version "${CMAKE_MATCH_1}")
	endif()
	execute_process(COMMAND "${GIT_EXECUTABLE}" rev-list --count HEAD WORKING_DIRECTORY "${SOURCE}"
		OUTPUT_VARIABLE count RESULT_VARIABLE count_failed OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
	if(NOT count_failed AND count MATCHES "^[0-9]+$")
		set(build "${count}")
	endif()
	execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short=7 HEAD WORKING_DIRECTORY "${SOURCE}"
		OUTPUT_VARIABLE hash RESULT_VARIABLE hash_failed OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
	if(NOT hash_failed AND hash)
		set(commit "${hash}")
		execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=no
			WORKING_DIRECTORY "${SOURCE}" OUTPUT_VARIABLE changes ERROR_QUIET)
		if(changes)
			set(dirty "+")
		endif()
	endif()
endif()
set(text "/* (made by cmake/build_info.cmake at each build: do not edit) */
#define SSF2T_VERSION      \"${version}\"
#define SSF2T_BUILD        ${build}
#define SSF2T_COMMIT       \"${commit}${dirty}\"
#define SSF2T_VERSION_TEXT \"v${version} build ${build} (${commit}${dirty})\"
")
if(EXISTS "${OUT}")
	file(READ "${OUT}" before)
endif()
if(NOT before STREQUAL text)
	file(WRITE "${OUT}" "${text}")
endif()
# (with -DJS=file, the same for the browser page, with the date of the build)
if(JS)
	string(TIMESTAMP date "%Y-%m-%d")
	set(script "/* (made by cmake/build_info.cmake at each build: do not edit) */
window.SSF2TBuild = { version: \"${version}\", build: ${build}, commit: \"${commit}${dirty}\", date: \"${date}\",
	uploadUrl: \"${UPLOAD_URL}\", model: \"${MODEL}\" };
")
	set(before "")
	if(EXISTS "${JS}")
		file(READ "${JS}" before)
	endif()
	if(NOT before STREQUAL script)
		file(WRITE "${JS}" "${script}")
	endif()
endif()
