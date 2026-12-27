#pragma once

#include <vector>

#include "CubieCube.hpp"
#include "Move.hpp"

namespace rubik {

// Thistlethwaite の 4 フェーズ法 (2 つ目のアルゴリズム, -a thistlethwaite)。
//
// 使える手を段階的に減らしながら、より小さな部分群へキューブを追い込む:
//   G0 = <U, D, R,  L,  F,  B >   (全部)
//   G1 = <U, D, R,  L,  F2, B2>   エッジの向きが全部正しい
//   G2 = <U, D, R2, L2, F2, B2>   + コーナーの向きが正しい・中層エッジが中層
//   G3 = <U2,D2,R2, L2, F2, B2>   + エッジが自分のスライス・コーナーが半回転だけで戻せる配置
//   G4 = { solved }
//
// 各フェーズは「今の状態」と「完成状態」の両側から幅優先探索し、
// 「同じ剰余類に入った (= 残りのフェーズで同じように解ける)」点で繋ぐ (双方向 BFS)。
// 表の事前計算が要らない代わりに、解は Kociemba より長い (平均 30 手台)。
struct PhasedSolution {
	std::vector<Move> moves;
	std::vector<int> phaseLengths; // 4 フェーズそれぞれの手数 (合計 = moves.size())
};

PhasedSolution solveThistlethwaite(const CubieCube& cube);

} // namespace rubik
