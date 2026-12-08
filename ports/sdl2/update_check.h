/**
 *    Name:        update_check.h
 *    Description: the check for updates: the project's latest release on GitHub against this build's version, in
 *                 the background, at most once a day; a newer one named on the title menu, whose row opens its page
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    The release is asked of GitHub's API (api.github.com/repos/ilitirit-za/ssf2t-decomp/releases/latest) over HTTPS
 *    by the system's own client: WinHTTP on Windows; elsewhere libcurl, looked for as the check starts (libcurl.so.4,
 *    libcurl.4.dylib) and not linked, so a system without it only goes unchecked. Nothing is downloaded but that
 *    answer, and nothing installed. Settings' Check for updates turns it off; settings.ini keeps when it last asked
 *    and the latest version it was told, so a newer one is named between checks too. A check that fails says why in
 *    the log, and nowhere else. SSF2T_UPDATE_URL asks another address (a test's: libcurl takes file:// too).
 */
#ifndef SSF2T_SDL2_UPDATE_CHECK_H
#define SSF2T_SDL2_UPDATE_CHECK_H

/* The check started in the background, if the settings have it on and the last was a day ago or more */
void update_check_start(void);

/* (each frame, the window's task) the check's answer taken in once it has come: written into the settings */
void update_check_frame(void);

/* The newer version known ("v0.3.0"), NULL when none is newer than this build */
const char *update_newer(void);

/* Its release page opened in the browser */
void update_open_page(void);

#endif
