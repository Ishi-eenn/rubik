#pragma once

#include <vector>

#include "CubieCube.hpp"
#include "Move.hpp"

namespace rubik {

// 2x2x2 (ポケットキューブ) のソルバー (--2x2)。
//
// 2x2x2 は 3x3x3 のコーナー 8 個だけのパズルなので、CubieCube のコーナー部分を使う。
// センターが無いのでキューブ全体の向きは自由: DBL のコーナーが DBL に正しい向きで
// 来るように全体を回して考えると、残りは U R F の 9 手だけで解ける。
// 状態数は 7! * 3^6 = 3,674,160 しかないので、全状態の最短手数を BFS で求めておき、
// 手数が 1 ずつ減る手をたどるだけで最短解 (HTM で最大 11 手) が得られる。
std::vector<Move> solvePocket(const CubieCube& cube);

// コーナーが「全体を回しただけの完成状態」になっているか (2x2x2 として完成か)
bool pocketSolved(const CubieCube& cube);

} // namespace rubik
