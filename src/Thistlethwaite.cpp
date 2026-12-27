#include "Thistlethwaite.hpp"

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <unordered_map>

namespace rubik {

namespace {

constexpr int kNumPhases = 4;

// フェーズ p で使ってよい手か
//   p0: 全部 / p1: F B は 180 度だけ / p2: + R L も 180 度だけ / p3: 全部 180 度だけ
bool allowed(int phase, Move m) {
	if (movePower(m) == 2)
		return true;
	const Face f = moveFace(m);
	switch (phase) {
	case 0: return true;
	case 1: return f != Face::F && f != Face::B;
	case 2: return f == Face::U || f == Face::D;
	default: return false;
	}
}

// エッジのスライス: 0 = M (UF UB DF DB), 1 = S (UR UL DR DL), 2 = E (FR FL BL BR)
char edgeSlice(int e) {
	if (e >= FR)
		return 2;
	return (e == UF || e == UB || e == DF || e == DB) ? 0 : 1;
}

using CornerPerm = std::array<uint8_t, kNumCorners>;

// G3 (半回転だけで作れる状態) に現れるコーナーの並べ方。96 通り
const std::vector<CornerPerm>& halfTurnCorners() {
	static const std::vector<CornerPerm> perms = [] {
		std::set<CornerPerm> seen{CubieCube::solved().cp};
		std::vector<CornerPerm> queue{CubieCube::solved().cp};
		for (size_t i = 0; i < queue.size(); ++i) {
			for (int f = 0; f < kNumFaces; ++f) {
				CubieCube c = CubieCube::solved();
				c.cp = queue[i];
				c.apply(makeMove(static_cast<Face>(f), 2));
				if (seen.insert(c.cp).second)
					queue.push_back(c.cp);
			}
		}
		return queue;
	}();
	return perms;
}

// フェーズ p の「識別子」: 状態 q が属する剰余類 G_{p+1} q を表す文字列。
// 2 つの状態 a, b の識別子が等しい <=> a b^-1 ∈ G_{p+1}
// (G_{p+1} の元 g を左から掛けると、ピースの名前が g で付け替わるだけなので、
//  付け替えで変わらない量を取り出せばよい)
std::string phaseId(const CubieCube& c, int phase) {
	std::string id;
	switch (phase) {
	case 0: // エッジの向き
		id.assign(c.eo.begin(), c.eo.end());
		break;
	case 1: // コーナーの向き + 各位置のエッジが中層エッジか
		id.assign(c.co.begin(), c.co.end());
		for (int i = 0; i < kNumEdges; ++i)
			id += static_cast<char>(c.ep[i] >= FR);
		break;
	case 2: {
		// 各位置のエッジのスライス + コーナーの並びを G3 の 96 通りで付け替えた最小形
		for (int i = 0; i < kNumEdges; ++i)
			id += edgeSlice(c.ep[i]);
		CornerPerm best{};
		best.fill(0xFF);
		for (const CornerPerm& g : halfTurnCorners()) {
			CornerPerm r;
			for (int i = 0; i < kNumCorners; ++i)
				r[i] = g[c.cp[i]];
			best = std::min(best, r);
		}
		id.append(best.begin(), best.end());
		break;
	}
	default: // 完成状態そのもの (向きはすべて 0 なので位置だけ)
		id.assign(c.cp.begin(), c.cp.end());
		id.append(c.ep.begin(), c.ep.end());
		break;
	}
	return id;
}

struct Node {
	CubieCube cube;
	int parent;
	Move move;
	bool forward;
};

// 根からこのノードまでの手順
std::vector<Move> pathTo(const std::vector<Node>& nodes, int i) {
	std::vector<Move> path;
	for (; nodes[i].parent >= 0; i = nodes[i].parent)
		path.push_back(nodes[i].move);
	std::reverse(path.begin(), path.end());
	return path;
}

std::vector<Move> inverted(std::vector<Move> seq) {
	std::reverse(seq.begin(), seq.end());
	for (Move& m : seq)
		m = inverseMove(m);
	return seq;
}

// 双方向 BFS で cube を G_{phase+1} に入れる手順を求める。
//   前向き: cube から手 A を適用した x A
//   後ろ向き: 完成状態から手 B を適用した B
//   識別子が一致したら x A B^-1 ∈ G_{phase+1} なので、解は A + B^-1
std::vector<Move> searchPhase(const CubieCube& cube, int phase) {
	const CubieCube goal = CubieCube::solved();
	const std::string startId = phaseId(cube, phase);
	if (startId == phaseId(goal, phase))
		return {};

	std::vector<Node> nodes{{cube, -1, 0, true}, {goal, -1, 0, false}};
	std::unordered_map<std::string, int> seen{{startId, 0},
	                                          {phaseId(goal, phase), 1}};
	for (size_t q = 0; q < nodes.size(); ++q) {
		for (Move m = 0; m < kNumMoves; ++m) {
			if (!allowed(phase, m))
				continue;
			if (nodes[q].parent >= 0 && moveFace(m) == moveFace(nodes[q].move))
				continue;
			const CubieCube next = nodes[q].cube * moveCube(m);
			const bool fwd = nodes[q].forward;
			std::string id = phaseId(next, phase);
			const auto it = seen.find(id);
			if (it == seen.end()) {
				seen.emplace(std::move(id), static_cast<int>(nodes.size()));
				nodes.push_back({next, static_cast<int>(q), m, fwd});
				continue;
			}
			const int other = it->second;
			if (nodes[other].forward == fwd)
				continue;
			// 両側が出会った
			std::vector<Move> sol;
			if (fwd) {
				sol = pathTo(nodes, static_cast<int>(q));
				sol.push_back(m);
				const std::vector<Move> back = inverted(pathTo(nodes, other));
				sol.insert(sol.end(), back.begin(), back.end());
			} else {
				sol = pathTo(nodes, other);
				sol.push_back(inverseMove(m));
				const std::vector<Move> back =
				    inverted(pathTo(nodes, static_cast<int>(q)));
				sol.insert(sol.end(), back.begin(), back.end());
			}
			return sol;
		}
	}
	return {}; // 到達不能 (物理的にあり得ない状態) のときだけ
}

// 同じ面の手が続いたらまとめる (R + R2 = R', R + R' = なし)。
// まとめた手は前のフェーズに数える。次のフェーズの手は前のフェーズの群にも
// 入っているので、前のフェーズの目標はまとめた後も保たれる。
void appendMerged(PhasedSolution& sol, Move m, int phase) {
	if (!sol.moves.empty() && moveFace(sol.moves.back()) == moveFace(m)) {
		// どのフェーズの手か (末尾から数えて最初に手数が残っているフェーズ)
		int owner = phase;
		while (sol.phaseLengths[owner] == 0)
			--owner;
		const int power = (movePower(sol.moves.back()) + movePower(m)) % 4;
		if (power == 0) {
			sol.moves.pop_back();
			--sol.phaseLengths[owner];
		} else {
			sol.moves.back() = makeMove(moveFace(m), power);
		}
		return;
	}
	sol.moves.push_back(m);
	++sol.phaseLengths[phase];
}

} // namespace

PhasedSolution solveThistlethwaite(const CubieCube& cube) {
	PhasedSolution sol;
	sol.phaseLengths.assign(kNumPhases, 0);
	CubieCube c = cube;
	for (int phase = 0; phase < kNumPhases; ++phase) {
		for (Move m : searchPhase(c, phase)) {
			c.apply(m);
			appendMerged(sol, m, phase);
		}
	}
	return sol;
}

} // namespace rubik
