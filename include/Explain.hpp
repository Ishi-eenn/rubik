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
	int edgesInSlice;    // 0..12 : 自分のスライス (M / S / E) に収まっているエッジ
	int cornersInTetrad; // 0..8  : 自分のテトラッド (4 個ずつの組) に収まっているコーナー
};

Progress measure(const CubieCube& c);

// ステップごとに表示する指標
enum class Metric {
	CornersOriented,
	EdgesOriented,
	MiddleEdges,
	CornersPlaced,
	EdgesPlaced,
	EdgesInSlice,
	CornersInTetrad,
};

struct MetricInfo {
	const char* column; // 表の列名 (短い)
	const char* label;  // 3D 表示のラベル (長い)
	int max;
};

const MetricInfo& metricInfo(Metric m);
int metricValue(const Progress& p, Metric m);

struct SolutionStep {
	std::string title;   // 例: "Orient"
	std::string moveset; // 使ってよい手
	std::string goal;    // このステップで何を達成するか
	std::string legend;  // 表の列の意味 (例: "oriented / in middle layer")
	std::vector<Metric> metrics;
	std::vector<Move> moves;
};

// 2 フェーズ法 (Kociemba) の区切りに従って解を 2 ステップに分ける
std::vector<SolutionStep> splitSolution(const std::vector<Move>& solution,
                                        int phase1Length);

// Thistlethwaite 法の区切り (4 フェーズの長さ) に従って解を 4 ステップに分ける
std::vector<SolutionStep> splitThistlethwaite(const std::vector<Move>& solution,
                                              const std::vector<int>& phaseLengths);

// 2x2x2: 最短解をそのまま 1 ステップとして扱う (指標なし)
std::vector<SolutionStep> pocketSteps(const std::vector<Move>& solution);

// ステップごとに、1 手ずつの進み具合を表にして出力する
void printSteps(std::ostream& os, const CubieCube& start,
                const std::vector<SolutionStep>& steps);

} // namespace rubik
