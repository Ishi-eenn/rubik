#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

#include "CubieCube.hpp"
#include "Explain.hpp"
#include "Move.hpp"
#include "Scramble.hpp"
#include "Solver.hpp"
#include "Tables.hpp"
#include "Viewer.hpp"

namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

// 起動からの合計時間の目標。課題の上限は 3 秒なので十分な余裕を持たせる
constexpr milliseconds kTotalBudget{1000};
constexpr milliseconds kMinSearch{100};

struct Options {
	bool visual = false;
	bool steps = false;
	int generate = 0;     // > 0 ならスクランブルを生成する (その長さ)
	int count = 1;        // 生成する個数
	long long seed = -1;  // < 0 ならランダム
	int timeMs = -1;      // < 0 なら kTotalBudget から自動
	const char* mix = nullptr;
};

void usage(const char* prog) {
	std::cerr
	    << "usage: " << prog << " [options] \"<scramble>\"\n"
	    << "       " << prog << " [options] -g <length> [-n <count>]\n"
	    << "\n"
	    << "  -v, --visual          show the scramble and the solution in 3D\n"
	    << "  -s, --steps           explain the solution step by step\n"
	    << "  -g, --generate <len>  solve a random scramble of <len> moves\n"
	    << "  -n, --count <n>       with -g: solve <n> scrambles and print stats\n"
	    << "      --seed <n>        with -g: random seed (reproducible scrambles)\n"
	    << "  -t, --time <ms>       search time per cube (default: "
	    << kTotalBudget.count() << "ms in total)\n";
}

bool parseInt(const char* s, long long lo, long long hi, long long& out) {
	char* end = nullptr;
	errno = 0;
	const long long v = std::strtoll(s, &end, 10);
	if (errno || end == s || *end || v < lo || v > hi)
		return false;
	out = v;
	return true;
}

bool fail(const std::string& msg) {
	std::cerr << "Error: " << msg << "\n";
	return false;
}

// オプションは課題の指定どおり '-' で始まり、スクランブルより前に置く
bool parseArgs(int argc, char** argv, Options& opt) {
	int i = 1;
	for (; i < argc && argv[i][0] == '-'; ++i) {
		const std::string a = argv[i];
		auto value = [&](long long lo, long long hi, long long& out) {
			if (i + 1 >= argc)
				return fail("option '" + a + "' needs a value");
			if (!parseInt(argv[++i], lo, hi, out))
				return fail("invalid value for '" + a + "': '" + argv[i] + "' (" +
				            std::to_string(lo) + ".." + std::to_string(hi) + ")");
			return true;
		};
		long long v = 0;
		if (a == "-v" || a == "--visual")
			opt.visual = true;
		else if (a == "-s" || a == "--steps")
			opt.steps = true;
		else if (a == "-g" || a == "--generate") {
			if (!value(1, 1000, v)) return false;
			opt.generate = static_cast<int>(v);
		} else if (a == "-n" || a == "--count") {
			if (!value(1, 100000, v)) return false;
			opt.count = static_cast<int>(v);
		} else if (a == "--seed") {
			if (!value(0, 0xFFFFFFFFLL, v)) return false;
			opt.seed = v;
		} else if (a == "-t" || a == "--time") {
			if (!value(1, 60000, v)) return false;
			opt.timeMs = static_cast<int>(v);
		} else
			return fail("unknown option: '" + a + "'");
	}

	const int rest = argc - i;
	if (opt.generate) {
		if (rest != 0)
			return fail("-g generates the scramble; do not pass one");
		if (opt.count > 1 && (opt.visual || opt.steps))
			return fail("-v and -s work with a single scramble (no -n)");
	} else {
		if (opt.count != 1 || opt.seed >= 0)
			return fail("-n and --seed need -g");
		if (rest != 1)
			return false;
		opt.mix = argv[i];
	}
	return true;
}

milliseconds searchBudget(const Options& opt, Clock::time_point start) {
	if (opt.timeMs > 0)
		return milliseconds(opt.timeMs);
	const auto elapsed =
	    std::chrono::duration_cast<milliseconds>(Clock::now() - start);
	return std::max(kMinSearch, kTotalBudget - elapsed);
}

// 1 つ解いて、通常どおり 1 行目に解法を出す (+ -s / -v)
int solveOne(int* argc, char** argv, const Options& opt,
             const std::vector<rubik::Move>& scramble, Clock::time_point start) {
	rubik::CubieCube cube = rubik::CubieCube::solved();
	cube.apply(scramble);

	rubik::Tables::get(); // 表の生成 (ここで時間を使うので、残りを探索に回す)
	rubik::Solver solver(searchBudget(opt, start));
	const std::vector<rubik::Move> solution = solver.solve(cube);

	if (opt.generate)
		std::cout << "Scramble: " << rubik::toString(scramble) << "\n";
	std::cout << rubik::toString(solution) << std::endl;

	if (opt.steps)
		rubik::printSteps(std::cout, cube,
		                  rubik::splitSolution(solution, solver.phase1Length()));
	if (opt.visual)
		rubik::runViewer(argc, argv, scramble, solution,
		                 static_cast<size_t>(solver.phase1Length()));
	return 0;
}

// -g -n: まとめて解いて統計を出す
int benchmark(const Options& opt, std::mt19937& rng, Clock::time_point start) {
	rubik::Tables::get();
	size_t total = 0, best = SIZE_MAX, worst = 0;
	double maxSec = 0, sumSec = 0;
	int failures = 0;

	for (int k = 1; k <= opt.count; ++k) {
		// 1 個目は表の生成時間も含めて計る (実際に ./rubik を 1 回動かすのと同じ条件)
		const auto t0 = k == 1 ? start : Clock::now();
		const std::vector<rubik::Move> scramble = rubik::randomScramble(opt.generate, rng);
		rubik::CubieCube cube = rubik::CubieCube::solved();
		cube.apply(scramble);
		rubik::Solver solver(opt.timeMs > 0 ? milliseconds(opt.timeMs)
		                                    : searchBudget(opt, t0));
		const std::vector<rubik::Move> solution = solver.solve(cube);
		const double sec = std::chrono::duration<double>(Clock::now() - t0).count();

		rubik::CubieCube check = cube;
		check.apply(solution);
		const bool ok = check.isSolved();
		failures += !ok;

		std::printf("#%-4d scramble: %s\n      solution: %s  (%zu moves, %.2fs)%s\n", k,
		            rubik::toString(scramble).c_str(),
		            rubik::toString(solution).c_str(), solution.size(), sec,
		            ok ? "" : "  [NOT SOLVED]");
		total += solution.size();
		best = std::min(best, solution.size());
		worst = std::max(worst, solution.size());
		maxSec = std::max(maxSec, sec);
		sumSec += sec;
	}
	std::printf("\n%d scrambles of %d moves: avg %.2f moves (min %zu, max %zu), "
	            "avg %.2fs, max %.2fs%s\n",
	            opt.count, opt.generate, static_cast<double>(total) / opt.count, best,
	            worst, sumSec / opt.count, maxSec,
	            failures ? "  [SOME NOT SOLVED]" : "");
	return failures ? 1 : 0;
}

} // namespace

int main(int argc, char** argv) {
	const auto start = Clock::now();

	Options opt;
	if (!parseArgs(argc, argv, opt)) {
		usage(argv[0]);
		return 1;
	}

	if (opt.generate) {
		std::mt19937 rng(opt.seed >= 0 ? static_cast<uint32_t>(opt.seed)
		                               : std::random_device{}());
		if (opt.count > 1)
			return benchmark(opt, rng, start);
		return solveOne(&argc, argv, opt, rubik::randomScramble(opt.generate, rng),
		                start);
	}

	std::vector<rubik::Move> scramble;
	try {
		scramble = rubik::parseSequence(opt.mix);
	} catch (const std::invalid_argument& e) {
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}
	return solveOne(&argc, argv, opt, scramble, start);
}
