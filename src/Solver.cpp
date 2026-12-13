#include "Solver.hpp"

#include <algorithm>

#include "Coord.hpp"
#include "Tables.hpp"

namespace rubik {

namespace {

constexpr int kNoFace = -10;

// 同じ面の連続 (R R') と、向かい合う面の逆順 (L R と R L は同じなので L R だけ許す) を省く
inline bool redundant(int face, int lastFace) {
	return face == lastFace || face + 3 == lastFace;
}

} // namespace

Solver::Solver(std::chrono::milliseconds timeLimit) : timeLimit_(timeLimit) {}

void Solver::tick() {
	if ((++nodes_ & 0xFFF) == 0 && !best_.empty() &&
	    std::chrono::steady_clock::now() >= deadline_)
		timeUp_ = true;
}

std::vector<Move> Solver::solve(const CubieCube& cube) {
	const Tables& t = Tables::get();
	deadline_ = std::chrono::steady_clock::now() + timeLimit_;
	cube_ = cube;
	best_.clear();
	bestLen_ = kMaxLength + 1;
	bestPhase1Len_ = 0;
	nodes_ = 0;
	timeUp_ = false;

	if (cube.isSolved())
		return {};

	const int tw = coord::twist(cube);
	const int fl = coord::flip(cube);
	const int sl = coord::sliceSorted(cube);
	const int comb = sl / coord::kSlicePerm;
	const int h = std::max(t.prunSliceTwist[comb * coord::kTwist + tw],
	                       t.prunSliceFlip[comb * coord::kFlip + fl]);

	// 長さ d1 の Phase 1 があっても合計は d1 以上なので、d1 >= bestLen_ なら打ち切り
	for (int d1 = h; d1 <= kMaxPhase1 && d1 < bestLen_ && !timeUp_; ++d1)
		phase1(tw, fl, sl, 0, d1, kNoFace);
	return best_;
}

void Solver::phase1(int twist, int flip, int slice, int depth, int togo,
                    int lastFace) {
	const Tables& t = Tables::get();
	tick();
	if (timeUp_)
		return;

	const int comb = slice / coord::kSlicePerm;
	const int h = std::max(t.prunSliceTwist[comb * coord::kTwist + twist],
	                       t.prunSliceFlip[comb * coord::kFlip + flip]);
	if (h > togo)
		return;

	if (togo == 0) {
		// 最後の手が U*, D*, X2 なら、1 手前で既に G1 に入っている
		// = より短い Phase 1 として探索済みなので重複を省く
		if (depth > 0) {
			const Move last = path_[depth - 1];
			const Face f = moveFace(last);
			if (f == Face::U || f == Face::D || movePower(last) == 2)
				return;
		}
		startPhase2(depth);
		return;
	}

	for (int m = 0; m < kNumMoves; ++m) {
		const int face = m / 3;
		if (redundant(face, lastFace))
			continue;
		path_[depth] = static_cast<Move>(m);
		phase1(t.twistMove[twist * kNumMoves + m], t.flipMove[flip * kNumMoves + m],
		       t.sliceSortedMove[slice * kNumMoves + m], depth + 1, togo - 1,
		       face);
		if (timeUp_)
			return;
	}
}

void Solver::startPhase2(int depth1) {
	const Tables& t = Tables::get();
	const int limit = std::min(bestLen_ - 1 - depth1, kMaxPhase2);
	if (limit < 0)
		return;

	// Phase 2 の座標は Phase 1 の座標からは分からないので、キュービーで計算し直す
	CubieCube c = cube_;
	for (int i = 0; i < depth1; ++i)
		c.apply(path_[i]);
	const int cp = coord::cornerPerm(c);
	const int ep = coord::udEdgePerm(c);
	const int sp = coord::sliceSorted(c);

	const int h = std::max(t.prunSliceCorner[sp * coord::kCornerPerm + cp],
	                       t.prunSliceEdge[sp * coord::kUdEdgePerm + ep]);
	const int lastFace =
	    depth1 > 0 ? static_cast<int>(moveFace(path_[depth1 - 1])) : kNoFace;

	for (int d2 = h; d2 <= limit; ++d2) {
		if (phase2(cp, ep, sp, depth1, d2, lastFace)) {
			bestLen_ = depth1 + d2;
			bestPhase1Len_ = depth1;
			best_.assign(path_, path_ + bestLen_);
			return;
		}
		if (timeUp_)
			return;
	}
}

bool Solver::phase2(int corner, int edge, int slice, int depth, int togo,
                    int lastFace) {
	const Tables& t = Tables::get();
	if (togo == 0)
		return corner == 0 && edge == 0 && slice == 0;
	tick();
	if (timeUp_)
		return false;

	for (int k = 0; k < kNumPhase2Moves; ++k) {
		const Move m = kPhase2Moves[k];
		const int face = static_cast<int>(moveFace(m));
		if (redundant(face, lastFace))
			continue;
		const int nc = t.cornerPermMove[corner * kNumPhase2Moves + k];
		const int ne = t.udEdgePermMove[edge * kNumPhase2Moves + k];
		const int ns = t.slicePermMove[slice * kNumPhase2Moves + k];
		const int h = std::max(t.prunSliceCorner[ns * coord::kCornerPerm + nc],
		                       t.prunSliceEdge[ns * coord::kUdEdgePerm + ne]);
		if (h > togo - 1)
			continue;
		path_[depth] = m;
		if (phase2(nc, ne, ns, depth + 1, togo - 1, face))
			return true;
		if (timeUp_)
			return false;
	}
	return false;
}

} // namespace rubik
