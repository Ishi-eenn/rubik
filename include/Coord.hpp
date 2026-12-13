#pragma once

#include "CubieCube.hpp"

// キュービー表現 <-> 整数座標 の変換。
// 2フェーズ法はキューブ全体ではなく、これらの「座標」の上で探索する。
// どの座標も完成状態で 0 になるように定義している。
namespace rubik::coord {

// --- Phase 1 用 ---
constexpr int kTwist = 2187;       // 3^7  : コーナーのひねり (8個目は残り7個から決まる)
constexpr int kFlip = 2048;        // 2^11 : エッジの反転     (12個目は残り11個から決まる)
constexpr int kSliceComb = 495;    // C(12,4): スライスエッジ(FR,FL,BL,BR)がどの4か所にあるか

// --- Phase 1/2 共通 ---
constexpr int kSliceSorted = 11880; // 495 * 24: スライスエッジの位置 + 並び順
                                    //   / 24 -> sliceComb,  % 24 -> slicePerm (Phase 2)

// --- Phase 2 用 (G1 = <U, D, R2, L2, F2, B2> の中だけで意味を持つ) ---
constexpr int kCornerPerm = 40320; // 8! : コーナーの並び
constexpr int kUdEdgePerm = 40320; // 8! : U/D 層のエッジ8個の並び
constexpr int kSlicePerm = 24;     // 4! : スライスエッジ4個の並び

int twist(const CubieCube& c);
void setTwist(CubieCube& c, int v);

int flip(const CubieCube& c);
void setFlip(CubieCube& c, int v);

int sliceSorted(const CubieCube& c);
void setSliceSorted(CubieCube& c, int v);

int cornerPerm(const CubieCube& c);
void setCornerPerm(CubieCube& c, int v);

// 前提: U/D エッジ (UR..DB) が位置 0..7 にある (= G1 の中)
int udEdgePerm(const CubieCube& c);
void setUdEdgePerm(CubieCube& c, int v);

} // namespace rubik::coord
