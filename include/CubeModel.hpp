#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "Move.hpp"

namespace rubik {

// 描画用の幾何モデル (OpenGL には依存しない)。
// 座標系: x = 右 (R), y = 上 (U), z = 手前 (F)。各キュービーの位置は -1..1 の整数。
struct Vec3i {
	int x, y, z;
	bool operator==(const Vec3i& o) const {
		return x == o.x && y == o.y && z == o.z;
	}
	int operator[](int axis) const { return axis == 0 ? x : axis == 1 ? y : z; }
};

enum class Color : uint8_t { White, Yellow, Green, Blue, Red, Orange };

struct Sticker {
	Vec3i normal; // 今どの向きを向いているか
	Color color;
};

struct Cubie {
	Vec3i pos;
	std::array<Sticker, 3> stickers;
	int numStickers; // センター 1, エッジ 2, コーナー 3
};

// 1 手が「どの軸の」「どの層を」「何回 (90度単位, 右手系で反時計回りが正)」回すか
struct MoveGeometry {
	int axis;  // 0 = x, 1 = y, 2 = z
	int layer; // +1 or -1
	int quarterTurns;
};

MoveGeometry moveGeometry(Move m);
Vec3i rotate(Vec3i v, int axis, int quarterTurns);
Color faceColor(Vec3i normal); // 完成状態でその向きの面が持つ色

class CubeModel {
public:
	CubeModel();

	void apply(Move m);
	bool isSolved() const;
	const std::vector<Cubie>& cubies() const { return cubies_; }

	static bool inLayer(const Cubie& c, const MoveGeometry& g) {
		return c.pos[g.axis] == g.layer;
	}

private:
	std::vector<Cubie> cubies_;
};

} // namespace rubik
