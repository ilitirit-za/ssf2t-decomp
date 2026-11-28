/**
 *    Name:        check.h
 *    Description: the tests' own small framework: TEST(name) { ... CHECK(...); CHECK_EQ(a, b); } and a main that runs
 *                 them all (or those whose names contain its argument), with no library beyond the standard one
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    One test file per executable defines CHECK_MAIN before including this, which gives it its main. A failing
 *    check prints its file, line and expression (and both values, for CHECK_EQ), and the test goes on; a test with a
 *    failing check fails, and the executable exits 1 when any did.
 */
#ifndef TESTS_CHECK_H
#define TESTS_CHECK_H

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace check
{

struct test_case
{
	const char *name;
	std::function<void()> body;
};

inline std::vector<test_case> &registry()
{
	static std::vector<test_case> tests;
	return tests;
}

inline int &failures()
{
	static int count = 0;
	return count;
}

struct registrar
{
	registrar(const char *name, std::function<void()> body) { registry().push_back({ name, std::move(body) }); }
};

template <typename T, typename = void>
struct printable : std::false_type
{
};
template <typename T>
struct printable<T, std::void_t<decltype(std::declval<std::ostream &>() << std::declval<const T &>())>> : std::true_type
{
};

template <typename T>
std::string shown(const T &value)
{
	std::ostringstream out;
	if constexpr (std::is_same_v<T, uint8_t> || std::is_same_v<T, int8_t>)
		out << int(value);
	else if constexpr (printable<T>::value)
		out << value;
	else
		out << "(a value)";
	return out.str();
}

inline void fail(const char *file, int line, const std::string &what)
{
	std::fprintf(stderr, "  %s:%d: %s\n", file, line, what.c_str());
	failures()++;
}

inline int run_all(int argc, char **argv)
{
	const char *only = argc > 1 ? argv[1] : nullptr;
	int failed = 0, ran = 0;
	for (const test_case &test : registry())
	{
		if (only && !std::strstr(test.name, only))
			continue;
		const int before = failures();
		test.body();
		ran++;
		const bool passed = failures() == before;
		std::printf("%s %s\n", passed ? "PASS" : "FAIL", test.name);
		failed += passed ? 0 : 1;
	}
	std::printf("%d of %d tests passed\n", ran - failed, ran);
	return failed ? 1 : 0;
}

} // namespace check

#define CHECK_JOIN2(a, b) a##b
#define CHECK_JOIN(a, b) CHECK_JOIN2(a, b)
#define TEST(name) \
	static void CHECK_JOIN(test_, name)(); \
	static check::registrar CHECK_JOIN(registrar_, name)(#name, CHECK_JOIN(test_, name)); \
	static void CHECK_JOIN(test_, name)()
#define CHECK(condition) \
	do { if (!(condition)) check::fail(__FILE__, __LINE__, "CHECK(" #condition ")"); } while (0)
#define CHECK_EQ(a, b) \
	do { const auto &check_a = (a); const auto &check_b = (b); if (!(check_a == check_b)) \
		check::fail(__FILE__, __LINE__, "CHECK_EQ(" #a ", " #b "): " + check::shown(check_a) + " != " + \
			check::shown(check_b)); } while (0)

#ifdef CHECK_MAIN
int main(int argc, char **argv)
{
	return check::run_all(argc, argv);
}
#endif

#endif
