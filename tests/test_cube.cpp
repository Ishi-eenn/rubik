#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <stdexcept>

#include "Coord.hpp"
#include "CubeModel.hpp"
#include "CubieCube.hpp"
#include "Explain.hpp"
#include "Move.hpp"
#include "Pocket.hpp"
#include "Scramble.hpp"
#include "Solver.hpp"
#include "Tables.hpp"
#include "Thistlethwaite.hpp"

using namespace rubik;

static int g_fail = 0;

#define CHECK(cond)                                                          \
	do {                                                                     \
		if (!(cond)) {                                                       \
			std::cerr << __FILE__ << ":" << __LINE__ << ": FAIL: " #cond     \
			          << std::endl;                                          \
			++g_fail;                                                        \
		}                                                                    \
	} while (0)

// 手順を繰り返して solved に戻るまでの回数
static int order(const std::vector<Move>& seq) {
	CubieCube c = CubieCube::solved();
	for (int n = 1; n <= 10000; ++n) {
		c.apply(seq);
		if (c.isSolved())
			return n;
	}
	return -1;
}

static void testBasicMoves() {
	for (Move m = 0; m < kNumMoves; ++m) {
		CHECK(moveCube(m).isValid());
		CHECK(!moveCube(m).isSolved());
		CubieCube c = CubieCube::solved();
		c.apply(m);
		c.apply(inverseMove(m));
		CHECK(c.isSolved());
	}
	for (int f = 0; f < kNumFaces; ++f) {
		CHECK(order({makeMove(static_cast<Face>(f), 1)}) == 4);
		CHECK(order({makeMove(static_cast<Face>(f), 2)}) == 2);
	}
}

static void testKnownOrders() {
	// 有名な手順の位数: どれか1つでも基本手の定義が間違っていればズレる
	CHECK(order(parseSequence("R U R' U'")) == 6);
	CHECK(order(parseSequence("R U")) == 105);
	CHECK(order(parseSequence("R U2 D' B D'")) == 1260);
	CHECK(order(parseSequence("F R")) == 105);
	CHECK(order(parseSequence("L D")) == 105);
	CHECK(order(parseSequence("B U")) == 105);
}

static void testRandomScramble() {
	std::mt19937 rng(42);
	for (int t = 0; t < 1000; ++t) {
		std::vector<Move> seq;
		for (int i = 0; i < 30; ++i)
			seq.push_back(static_cast<Move>(rng() % kNumMoves));
		CubieCube c = CubieCube::solved();
		c.apply(seq);
		CHECK(c.isValid());
		for (auto it = seq.rbegin(); it != seq.rend(); ++it)
			c.apply(inverseMove(*it));
		CHECK(c.isSolved());
	}
}

static void testParse() {
	auto seq = parseSequence("  R2 D'   B' D F2 R F2 R2 U L' ");
	CHECK(seq.size() == 10);
	CHECK(toString(seq) == "R2 D' B' D F2 R F2 R2 U L'");
	CHECK(parseSequence("").empty());

	const char* bad[] = {"M", "x", "R3", "R''", "r", "R2'", "RU", "R,"};
	for (const char* s : bad) {
		bool threw = false;
		try {
			parseSequence(s);
		} catch (const std::invalid_argument&) {
			threw = true;
		}
		CHECK(threw);
	}
}

template <class Get, class Set>
static void checkRoundTrip(const char* name, int n, Get get, Set set) {
	int bad = 0;
	for (int i = 0; i < n; ++i) {
		CubieCube c = CubieCube::solved();
		set(c, i);
		if (get(c) != i)
			++bad;
	}
	if (bad) {
		std::cerr << "round trip failed for " << name << ": " << bad << std::endl;
		++g_fail;
	}
}

static void testCoords() {
	CubieCube s = CubieCube::solved();
	CHECK(coord::twist(s) == 0);
	CHECK(coord::flip(s) == 0);
	CHECK(coord::sliceSorted(s) == 0);
	CHECK(coord::cornerPerm(s) == 0);
	CHECK(coord::udEdgePerm(s) == 0);

	checkRoundTrip("twist", coord::kTwist, coord::twist, coord::setTwist);
	checkRoundTrip("flip", coord::kFlip, coord::flip, coord::setFlip);
	checkRoundTrip("sliceSorted", coord::kSliceSorted, coord::sliceSorted,
	               coord::setSliceSorted);
	checkRoundTrip("cornerPerm", coord::kCornerPerm, coord::cornerPerm,
	               coord::setCornerPerm);
	checkRoundTrip("udEdgePerm", coord::kUdEdgePerm, coord::udEdgePerm,
	               coord::setUdEdgePerm);
}

// 移動表が「キューブに手を適用してから座標を読む」と一致するか
static void testMoveTables() {
	const Tables& t = Tables::get();
	std::mt19937 rng(7);
	for (int trial = 0; trial < 300; ++trial) {
		CubieCube c = CubieCube::solved();
		for (int i = 0; i < 25; ++i)
			c.apply(static_cast<Move>(rng() % kNumMoves));
		for (Move m = 0; m < kNumMoves; ++m) {
			CubieCube d = c * moveCube(m);
			CHECK(t.twistMove[coord::twist(c) * kNumMoves + m] == coord::twist(d));
			CHECK(t.flipMove[coord::flip(c) * kNumMoves + m] == coord::flip(d));
			CHECK(t.sliceSortedMove[coord::sliceSorted(c) * kNumMoves + m] ==
			      coord::sliceSorted(d));
		}

		// G1 内のランダム状態で Phase 2 の表を確認
		CubieCube g = CubieCube::solved();
		for (int i = 0; i < 25; ++i)
			g.apply(kPhase2Moves[rng() % kNumPhase2Moves]);
		CHECK(coord::twist(g) == 0 && coord::flip(g) == 0 &&
		      coord::sliceSorted(g) < coord::kSlicePerm);
		for (int k = 0; k < kNumPhase2Moves; ++k) {
			CubieCube d = g * moveCube(kPhase2Moves[k]);
			CHECK(t.cornerPermMove[coord::cornerPerm(g) * kNumPhase2Moves + k] ==
			      coord::cornerPerm(d));
			CHECK(t.udEdgePermMove[coord::udEdgePerm(g) * kNumPhase2Moves + k] ==
			      coord::udEdgePerm(d));
			CHECK(t.slicePermMove[coord::sliceSorted(g) * kNumPhase2Moves + k] ==
			      coord::sliceSorted(d));
		}
	}

	// 枝刈り表は全マス埋まっているはず (G1 / Phase1 の座標は全て到達可能)
	for (auto* p : {&t.prunSliceTwist, &t.prunSliceFlip, &t.prunSliceCorner,
	                &t.prunSliceEdge})
		CHECK(std::find(p->begin(), p->end(), 0xFF) == p->end());
}

static void testSolver() {
	std::mt19937 rng(2024);
	const int kTrials = 50;
	int total = 0, worst = 0;
	for (int trial = 0; trial < kTrials; ++trial) {
		CubieCube c = CubieCube::solved();
		for (int i = 0; i < 40; ++i)
			c.apply(static_cast<Move>(rng() % kNumMoves));
		Solver solver(std::chrono::milliseconds(100));
		std::vector<Move> sol = solver.solve(c);
		c.apply(sol);
		CHECK(c.isSolved());
		total += static_cast<int>(sol.size());
		worst = std::max(worst, static_cast<int>(sol.size()));
	}
	std::cout << "solver: avg " << static_cast<double>(total) / kTrials
	          << " moves, worst " << worst << " (100ms/cube)" << std::endl;

	Solver solver(std::chrono::milliseconds(100));
	CHECK(solver.solve(CubieCube::solved()).empty());
}

// 描画モデルの回転方向が記法 (時計回り) と CubieCube の定義に一致するか
static void testCubeModel() {
	auto movedTo = [](const char* seq, Vec3i from) {
		CubeModel m;
		size_t idx = 0;
		for (size_t i = 0; i < m.cubies().size(); ++i)
			if (m.cubies()[i].pos == from)
				idx = i;
		for (Move mv : parseSequence(seq))
			m.apply(mv);
		return m.cubies()[idx].pos;
	};
	// R: DFR -> URF (前面が上へ),  U: URF -> UFL (前面が左へ),  F: UFL -> URF (上面が右へ)
	CHECK((movedTo("R", {1, -1, 1}) == Vec3i{1, 1, 1}));
	CHECK((movedTo("U", {1, 1, 1}) == Vec3i{-1, 1, 1}));
	CHECK((movedTo("F", {-1, 1, 1}) == Vec3i{1, 1, 1}));
	// L, D, B は向かいの面と逆向き: L は上面が前へ、D は前面が右へ、B は上面が左へ
	CHECK((movedTo("L", {-1, 1, 1}) == Vec3i{-1, -1, 1}));
	CHECK((movedTo("D", {1, -1, 1}) == Vec3i{1, -1, -1}));
	CHECK((movedTo("B", {1, 1, -1}) == Vec3i{-1, 1, -1}));

	CHECK(CubeModel().isSolved());
	CubeModel m;
	m.apply(parseSequence("R")[0]);
	CHECK(!m.isSolved());

	// スクランブル + ソルバーの解で、描画モデルも完成する
	std::mt19937 rng(99);
	for (int trial = 0; trial < 10; ++trial) {
		std::vector<Move> scr;
		for (int i = 0; i < 30; ++i)
			scr.push_back(static_cast<Move>(rng() % kNumMoves));
		CubieCube c = CubieCube::solved();
		c.apply(scr);
		Solver solver(std::chrono::milliseconds(50));
		CubeModel model;
		for (Move mv : scr)
			model.apply(mv);
		CHECK(!model.isSolved());
		for (Move mv : solver.solve(c))
			model.apply(mv);
		CHECK(model.isSolved());
	}
}

// Step 1 の終わりで G1 (向き全部 OK + 中層エッジが中層) に入っていること
static void testSteps() {
	std::mt19937 rng(5);
	for (int trial = 0; trial < 20; ++trial) {
		CubieCube c = CubieCube::solved();
		for (int i = 0; i < 30; ++i)
			c.apply(static_cast<Move>(rng() % kNumMoves));
		Solver solver(std::chrono::milliseconds(50));
		const std::vector<Move> sol = solver.solve(c);
		const auto steps = splitSolution(sol, solver.phase1Length());
		CHECK(steps.size() == 2);
		CHECK(steps[0].moves.size() + steps[1].moves.size() == sol.size());

		CubieCube d = c;
		d.apply(steps[0].moves);
		const Progress p = measure(d);
		CHECK(p.cornersOriented == 8 && p.edgesOriented == 12 && p.middleEdges == 4);
		for (Move m : steps[1].moves) {
			const Face f = moveFace(m);
			CHECK(f == Face::U || f == Face::D || movePower(m) == 2);
		}
		d.apply(steps[1].moves);
		CHECK(d.isSolved());
	}
	const Progress solved = measure(CubieCube::solved());
	CHECK(solved.cornersPlaced == 8 && solved.edgesPlaced == 12);
}

static void testScramble() {
	std::mt19937 rng(11);
	for (int len : {1, 2, 3, 25, 100}) {
		const std::vector<Move> s = randomScramble(len, rng);
		CHECK(static_cast<int>(s.size()) == len);
		for (size_t i = 1; i < s.size(); ++i) {
			const int f = static_cast<int>(moveFace(s[i]));
			const int prev = static_cast<int>(moveFace(s[i - 1]));
			CHECK(f != prev);
			if (i >= 2)
				CHECK(!(f == static_cast<int>(moveFace(s[i - 2])) &&
				        (f + 3) % kNumFaces == prev));
		}
		CHECK(parseSequence(toString(s)) == s);
	}
	// 同じシードなら同じスクランブル
	std::mt19937 a(123), b(123);
	CHECK(randomScramble(30, a) == randomScramble(30, b));
}

// Thistlethwaite: 解けること・各フェーズの後で目標の部分群に入っていること
static void testThistlethwaite() {
	std::mt19937 rng(77);
	int total = 0;
	const int kTrials = 50;
	for (int trial = 0; trial < kTrials; ++trial) {
		CubieCube c = CubieCube::solved();
		for (int i = 0; i < 40; ++i)
			c.apply(static_cast<Move>(rng() % kNumMoves));
		const PhasedSolution sol = solveThistlethwaite(c);
		CHECK(sol.phaseLengths.size() == 4);
		const auto steps = splitThistlethwaite(sol.moves, sol.phaseLengths);
		CHECK(steps.size() == 4);

		CubieCube d = c;
		d.apply(steps[0].moves);
		CHECK(measure(d).edgesOriented == 12);
		d.apply(steps[1].moves);
		for (Move m : steps[1].moves)
			CHECK(movePower(m) == 2 || (moveFace(m) != Face::F && moveFace(m) != Face::B));
		const Progress p2 = measure(d);
		CHECK(p2.cornersOriented == 8 && p2.middleEdges == 4);
		d.apply(steps[2].moves);
		for (Move m : steps[2].moves)
			CHECK(movePower(m) == 2 || moveFace(m) == Face::U || moveFace(m) == Face::D);
		const Progress p3 = measure(d);
		CHECK(p3.edgesInSlice == 12 && p3.cornersInTetrad == 8);
		for (Move m : steps[3].moves)
			CHECK(movePower(m) == 2);
		d.apply(steps[3].moves);
		CHECK(d.isSolved());
		// 同じ面の手が続かない (まとめてある)
		for (size_t i = 1; i < sol.moves.size(); ++i)
			CHECK(moveFace(sol.moves[i]) != moveFace(sol.moves[i - 1]));
		total += static_cast<int>(sol.moves.size());
	}
	std::cout << "thistlethwaite: avg " << static_cast<double>(total) / kTrials
	          << " moves" << std::endl;
	CHECK(solveThistlethwaite(CubieCube::solved()).moves.empty());
}

// 2x2x2: 解けること・最短であること (短いスクランブルより長くならない)
static void testPocket() {
	CHECK(solvePocket(CubieCube::solved()).empty());
	CHECK(pocketSolved(CubieCube::solved()));
	// 持ち替え (R L' は 2x2x2 では全体を回しただけ) は完成扱い
	CHECK(pocketSolved([] {
		CubieCube c = CubieCube::solved();
		c.apply(parseSequence("R L'"));
		return c;
	}()));
	CHECK(!pocketSolved(moveCube(makeMove(Face::R, 1))));

	std::mt19937 rng(8);
	int worst = 0;
	for (int trial = 0; trial < 300; ++trial) {
		const int len = trial % 12;
		std::vector<Move> scr;
		for (int i = 0; i < len; ++i)
			scr.push_back(static_cast<Move>(rng() % kNumMoves));
		CubieCube c = CubieCube::solved();
		c.apply(scr);
		const std::vector<Move> sol = solvePocket(c);
		CHECK(static_cast<int>(sol.size()) <= len); // 最短なのでスクランブル以下
		CHECK(sol.size() <= 11);                    // 2x2x2 の神の数 (HTM)
		c.apply(sol);
		CHECK(pocketSolved(c));
		worst = std::max(worst, static_cast<int>(sol.size()));
	}
	// 1 手のスクランブルは 1 手 (L は R の持ち替えでも解ける)
	for (Move m = 0; m < kNumMoves; ++m) {
		CubieCube c = CubieCube::solved();
		c.apply(m);
		CHECK(solvePocket(c).size() == 1);
	}
	std::cout << "pocket: worst " << worst << " moves" << std::endl;
}

int main() {
	testScramble();
	testSteps();
	testCubeModel();
	testBasicMoves();
	testKnownOrders();
	testRandomScramble();
	testParse();
	testCoords();
	testMoveTables();
	testSolver();
	testThistlethwaite();
	testPocket();
	if (g_fail) {
		std::cerr << g_fail << " check(s) failed" << std::endl;
		return EXIT_FAILURE;
	}
	std::cout << "all tests passed" << std::endl;
	return EXIT_SUCCESS;
}
