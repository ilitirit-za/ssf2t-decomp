/**
 *    Name:        update_check.cpp
 *    Description: the check for updates (update_check.h)
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    The answer is the release's JSON, of which only its tag_name is read ("v0.3.0": a version of three numbers, with
 *    or without the v); the page is the release's own on github.com. The request is made on a thread of its own and
 *    its answer handed over under a lock; the window's task takes it in (update_check_frame), so that the settings
 *    are only ever written from there. libcurl's functions are looked up by name, its option numbers those of curl.h,
 *    which keeps them from release to release; once loaded it stays loaded.
 */
#include "update_check.h"

#include "build_info.h"
#include "settings.h"
#include "frontend.h"

#include <SDL.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#endif

namespace
{

constexpr const char *kLatest = "https://api.github.com/repos/ilitirit-za/ssf2t-decomp/releases/latest";
constexpr const char *kPages = "https://github.com/ilitirit-za/ssf2t-decomp/releases/tag/";
constexpr const char *kAgent = "ssf2t-decomp/" SSF2T_VERSION;    // (GitHub's API wants a User-Agent)
constexpr long kSeconds = 10;                  // the most a request takes
constexpr size_t kMost = 1024 * 1024;          // the most of an answer read
constexpr long long kEvery = 24 * 60 * 60;     // seconds between two checks

// what the check's thread hands the window's task (leaked on purpose: the thread may outlive the window's end)
struct answer
{
	std::mutex lock;
	bool ready = false;
	std::string latest;    // the release's tag, "" if the check failed
	std::string why;       // why it failed
};
answer *g_answer;

// a version's three numbers ("v0.3.0", "0.3.0"): false if it is not one
bool version_of(const std::string &text, int numbers[3])
{
	const char *at = text.c_str();
	if (*at == 'v' || *at == 'V')
		at++;
	for (int index = 0; index < 3; index++)
	{
		if (*at < '0' || *at > '9')
			return false;
		char *end = nullptr;
		const long value = std::strtol(at, &end, 10);
		if (value < 0 || value > 99999)
			return false;
		numbers[index] = int(value);
		at = end;
		if (index < 2 && *at++ != '.')
			return false;
	}
	return *at == '\0';
}

// whether 'latest' is a version newer than this build's
bool newer(const std::string &latest)
{
	int theirs[3], ours[3];
	if (!version_of(latest, theirs) || !version_of(SSF2T_VERSION, ours))
		return false;
	for (int index = 0; index < 3; index++)
		if (theirs[index] != ours[index])
			return theirs[index] > ours[index];
	return false;
}

// a JSON string's value by its key (the first of that key): "" where there is none
std::string json_string(const std::string &json, const char *key)
{
	const std::string quoted = std::string("\"") + key + "\"";
	size_t at = json.find(quoted);
	if (at == std::string::npos)
		return "";
	at += quoted.size();
	while (at < json.size() && (json[at] == ' ' || json[at] == '\t' || json[at] == '\r' || json[at] == '\n'))
		at++;
	if (at >= json.size() || json[at++] != ':')
		return "";
	while (at < json.size() && (json[at] == ' ' || json[at] == '\t' || json[at] == '\r' || json[at] == '\n'))
		at++;
	if (at >= json.size() || json[at++] != '"')
		return "";
	std::string value;
	while (at < json.size() && json[at] != '"' && value.size() < 64)
		value += json[at++];
	return at < json.size() ? value : "";
}

#ifdef _WIN32

// The answer by WinHTTP: false (and why) where there is none
bool fetch(const std::string &url, std::string &body, std::string &why)
{
	std::wstring wide(url.begin(), url.end());
	URL_COMPONENTS parts = {};
	wchar_t host[256], path[2048];
	parts.dwStructSize = sizeof(parts);
	parts.lpszHostName = host;
	parts.dwHostNameLength = DWORD(sizeof(host) / sizeof(host[0]));
	parts.lpszUrlPath = path;
	parts.dwUrlPathLength = DWORD(sizeof(path) / sizeof(path[0]));
	if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts))
	{
		why = "the address cannot be read";
		return false;
	}
	const std::wstring agent(kAgent, kAgent + std::strlen(kAgent));
	// (the system's proxy where it has one: automatic from Windows 8.1, else the one set for WinHTTP)
	HINTERNET session = WinHttpOpen(agent.c_str(), 4 /* WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY */, WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);
	if (!session)
		session = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
			WINHTTP_NO_PROXY_BYPASS, 0);
	if (!session)
	{
		why = "WinHTTP cannot be opened";
		return false;
	}
	const int milliseconds = int(kSeconds * 1000);
	WinHttpSetTimeouts(session, milliseconds, milliseconds, milliseconds, milliseconds);
	HINTERNET connection = WinHttpConnect(session, host, parts.nPort, 0);
	HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path, nullptr, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES, parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0) : nullptr;
	bool done = false;
	if (!request)
		why = "no connection to " + url;
	else if (!WinHttpSendRequest(request, L"Accept: application/vnd.github+json\r\n", DWORD(-1), WINHTTP_NO_REQUEST_DATA,
		0, 0, 0) || !WinHttpReceiveResponse(request, nullptr))
	{
		const DWORD error = GetLastError();
		// (WinHTTP's commonest, by name)
		why = error == 12007 ? "the server's name cannot be found (no connection?)" : error == 12002 ? "no answer in time"
			: error == 12029 ? "the server cannot be reached" : error == 12175 ? "the secure connection failed"
			: "no answer (WinHTTP error " + std::to_string(error) + ")";
	}
	else
	{
		DWORD status = 0, size = sizeof(status);
		WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
			&status, &size, WINHTTP_NO_HEADER_INDEX);
		char chunk[4096];
		DWORD got = 0;
		while (body.size() < kMost && WinHttpReadData(request, chunk, sizeof(chunk), &got) && got > 0)
			body.append(chunk, got);
		done = status == 200;
		if (!done)
			why = "the answer was " + std::to_string(status);
	}
	if (request)
		WinHttpCloseHandle(request);
	if (connection)
		WinHttpCloseHandle(connection);
	WinHttpCloseHandle(session);
	return done;
}

#else

// libcurl's, as curl.h has them
typedef void CURL;
typedef int CURLcode;
constexpr int kCurlWriteData = 10001, kCurlUrl = 10002, kCurlUserAgent = 10018, kCurlTimeout = 13,
	kCurlConnectTimeout = 78, kCurlFollowLocation = 52, kCurlNoSignal = 99, kCurlWriteFunction = 20011;
constexpr int kCurlResponseCode = 0x200002;    // (CURLINFO_RESPONSE_CODE)

size_t keep(char *data, size_t size, size_t count, void *into)
{
	std::string *body = static_cast<std::string *>(into);
	const size_t bytes = size * count;
	if (body->size() + bytes > kMost)
		return 0;    // (too much: the transfer stops)
	body->append(data, bytes);
	return bytes;
}

// The answer by libcurl: false (and why) where there is none
bool fetch(const std::string &url, std::string &body, std::string &why)
{
	static const char *const libraries[] = { "libcurl.so.4", "libcurl.so", "libcurl.4.dylib", "libcurl.dylib" };
	void *library = nullptr;
	for (const char *name : libraries)
		if (!library)
			library = SDL_LoadObject(name);
	if (!library)
	{
		why = "libcurl is not installed";
		return false;
	}
	auto init = (CURL * (*)(void))SDL_LoadFunction(library, "curl_easy_init");
	auto set = (CURLcode(*)(CURL *, int, ...))SDL_LoadFunction(library, "curl_easy_setopt");
	auto perform = (CURLcode(*)(CURL *))SDL_LoadFunction(library, "curl_easy_perform");
	auto info = (CURLcode(*)(CURL *, int, ...))SDL_LoadFunction(library, "curl_easy_getinfo");
	auto cleanup = (void (*)(CURL *))SDL_LoadFunction(library, "curl_easy_cleanup");
	auto error = (const char *(*)(CURLcode))SDL_LoadFunction(library, "curl_easy_strerror");
	CURL *curl = init && set && perform && info && cleanup && error ? init() : nullptr;
	if (!curl)
	{
		why = "libcurl cannot be used";
		return false;
	}
	set(curl, kCurlUrl, url.c_str());
	set(curl, kCurlUserAgent, kAgent);
	set(curl, kCurlFollowLocation, 1L);
	set(curl, kCurlTimeout, kSeconds);
	set(curl, kCurlConnectTimeout, kSeconds);
	set(curl, kCurlNoSignal, 1L);
	set(curl, kCurlWriteFunction, keep);
	set(curl, kCurlWriteData, &body);
	const CURLcode result = perform(curl);
	long status = 0;
	info(curl, kCurlResponseCode, &status);
	cleanup(curl);
	// (libcurl is left loaded: its TLS library may keep state of its own to the process's end)
	if (result != 0)
	{
		why = error(result);
		return false;
	}
	// (a file:// answer, a test's, has no status)
	if (status != 200 && !(status == 0 && url.rfind("file://", 0) == 0))
	{
		why = "the answer was " + std::to_string(status);
		return false;
	}
	return true;
}

#endif

void check(answer *into, std::string url)
{
	std::string body, why, latest;
	if (fetch(url, body, why))
	{
		latest = json_string(body, "tag_name");
		int numbers[3];
		if (!version_of(latest, numbers))
		{
			why = "the answer has no release version in it";
			latest.clear();
		}
	}
	std::lock_guard<std::mutex> held(into->lock);
	into->latest = latest;
	into->why = why;
	into->ready = true;
}

} // namespace

void update_check_start(void)
{
	if (!port_settings.update_check || g_answer)
		return;
	const long long now = (long long)std::time(nullptr);
	const char *url = std::getenv("SSF2T_UPDATE_URL");
	if (!url && port_settings.update_checked > 0 && now - port_settings.update_checked < kEvery
		&& now >= port_settings.update_checked)
		return;    // (asked within the day: the version it was told stands)
	g_answer = new answer;
	std::thread(check, g_answer, std::string(url ? url : kLatest)).detach();
}

void update_check_frame(void)
{
	if (!g_answer)
		return;
	std::string latest, why;
	{
		std::lock_guard<std::mutex> held(g_answer->lock);
		if (!g_answer->ready)
			return;
		latest = g_answer->latest;
		why = g_answer->why;
	}
	g_answer = nullptr;    // (taken: its thread is done with it, and it is left be)
	if (latest.empty())
	{
		std::fprintf(stderr, "update: cannot check: %s\n", why.c_str());
		return;    // (asked again at the next start)
	}
	std::fprintf(stderr, newer(latest) ? "update: %s is available (this is v%s)\n" : "update: %s is the latest (this is v%s)\n",
		latest.c_str(), SSF2T_VERSION);
	port_settings.update_checked = (long long)std::time(nullptr);
	SDL_strlcpy(port_settings.update_latest, latest.c_str(), sizeof(port_settings.update_latest));
	frontend_save_settings();
}

const char *update_newer(void)
{
	if (!port_settings.update_check || !newer(port_settings.update_latest))
		return nullptr;
	return port_settings.update_latest;
}

void update_open_page(void)
{
	const char *latest = update_newer();
	if (!latest)
		return;
	const std::string page = std::string(kPages) + latest;
	if (SDL_OpenURL(page.c_str()) != 0)
		std::fprintf(stderr, "update: the page cannot be opened (%s): %s\n", SDL_GetError(), page.c_str());
}
