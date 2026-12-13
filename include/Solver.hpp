#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "CubieCube.hpp"
#include "Move.hpp"

namespace rubik {

// Kociemba の 2 フェーズ法。
//
// Phase 1: 任意の状態 -> G1 = <U, D, R2, L2, F2, B2>
//          (ひねり 0・反転 0・スライスエッジが中層) に入れる。18 手を使う
// Phase 2: G1 の中で完成させる。G1 を保つ 10 手だけを使う
//
// Phase 1 の長さを 0, 1, 2, ... と伸ばしながら Phase 1 の解を全部列挙し、
// それぞれに最短の Phase 2 を繋げる。より短い合計が見つかるたびに更新し、
// 制限時間に達するか、それ以上縮まないことが分かった時点で打ち切る。
class Solver {
public:
	explicit Solver(std::chrono::milliseconds timeLimit);

	// 最初の解は必ず返す (時間制限は、解が 1 つ見つかった後にだけ効く)
	std::vector<Move> solve(const CubieCube& cube);

	// 直前の solve() が返した解のうち、先頭何手が Phase 1 か
	int phase1Length() const { return bestPhase1Len_; }

private:
	static constexpr int kMaxPhase1 = 20;
	static constexpr int kMaxPhase2 = 18;
	static constexpr int kMaxLength = kMaxPhase1 + kMaxPhase2;

	void phase1(int twist, int flip, int slice, int depth, int togo, int lastFace);
	void startPhase2(int depth1);
	bool phase2(int corner, int edge, int slice, int depth, int togo,
	            int lastFace);
	void tick();

	std::chrono::milliseconds timeLimit_;
	std::chrono::steady_clock::time_point deadline_;
	CubieCube cube_;
	Move path_[kMaxLength];
	std::vector<Move> best_;
	int bestLen_ = 0;
	int bestPhase1Len_ = 0;
	uint64_t nodes_ = 0;
	bool timeUp_ = false;
};

} // namespace rubik
