#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "CubieCube.hpp"
#include "Move.hpp"

namespace rubik {

// 人間が見て分かる「進み具合」の指標
struct Progress {
	int cornersOriented; // 0..8  : U/D 色のステッカーが U/D 面を向いているコーナー
	int edgesOriented;   // 0..12 : 向きが正しいエッジ
	int middleEdges;     // 0..4  : 中層に収まっている中層エッジ (FR FL BL BR)
	int cornersPlaced;   // 0..8  : 正しい位置にあるコーナー
	int edgesPlaced;     // 0..12 : 正しい位置にあるエッジ
};

Progress measure(const CubieCube& c);

struct SolutionStep {
	std::string title;   // 例: "Orient"
	std::string moveset; // 使ってよい手
	std::string goal;    // このステップで何を達成するか
	std::vector<Move> moves;
};

// 2 フェーズ法の区切りに従って解を 2 ステップに分ける
std::vector<SolutionStep> splitSolution(const std::vector<Move>& solution,
                                        int phase1Length);

// ステップごとに、1 手ずつの進み具合を表にして出力する
void printSteps(std::ostream& os, const CubieCube& start,
                const std::vector<SolutionStep>& steps);

} // namespace rubik
