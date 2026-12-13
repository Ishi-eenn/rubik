#include "CubeModel.hpp"

namespace rubik {

namespace {

// 軸まわりに +90度 (右手系: 軸の + 側から見て反時計回り)
Vec3i rotate90(Vec3i v, int axis) {
	switch (axis) {
	case 0: return {v.x, -v.z, v.y};
	case 1: return {v.z, v.y, -v.x};
	default: return {-v.y, v.x, v.z};
	}
}

} // namespace

MoveGeometry moveGeometry(Move m) {
	// 面を外側から見て時計回り = 外向き法線まわりに -90度
	static const MoveGeometry kBase[kNumFaces] = {
		{1, +1, -1}, // U
		{0, +1, -1}, // R
		{2, +1, -1}, // F
		{1, -1, +1}, // D
		{0, -1, +1}, // L
		{2, -1, +1}, // B
	};
	MoveGeometry g = kBase[static_cast<int>(moveFace(m))];
	switch (movePower(m)) {
	case 2: g.quarterTurns *= 2; break;
	case 3: g.quarterTurns = -g.quarterTurns; break;
	default: break;
	}
	return g;
}

Vec3i rotate(Vec3i v, int axis, int quarterTurns) {
	for (int k = ((quarterTurns % 4) + 4) % 4; k > 0; --k)
		v = rotate90(v, axis);
	return v;
}

Color faceColor(Vec3i n) {
	if (n.y == 1) return Color::White;
	if (n.y == -1) return Color::Yellow;
	if (n.z == 1) return Color::Green;
	if (n.z == -1) return Color::Blue;
	if (n.x == 1) return Color::Red;
	return Color::Orange;
}

CubeModel::CubeModel() {
	for (int x = -1; x <= 1; ++x)
		for (int y = -1; y <= 1; ++y)
			for (int z = -1; z <= 1; ++z) {
				if (x == 0 && y == 0 && z == 0)
					continue;
				Cubie c{{x, y, z}, {}, 0};
				const Vec3i normals[3] = {{x, 0, 0}, {0, y, 0}, {0, 0, z}};
				for (const Vec3i& n : normals)
					if (n.x || n.y || n.z)
						c.stickers[c.numStickers++] = {n, faceColor(n)};
				cubies_.push_back(c);
			}
}

void CubeModel::apply(Move m) {
	const MoveGeometry g = moveGeometry(m);
	for (Cubie& c : cubies_) {
		if (!inLayer(c, g))
			continue;
		c.pos = rotate(c.pos, g.axis, g.quarterTurns);
		for (int i = 0; i < c.numStickers; ++i)
			c.stickers[i].normal = rotate(c.stickers[i].normal, g.axis, g.quarterTurns);
	}
}

bool CubeModel::isSolved() const {
	for (const Cubie& c : cubies_)
		for (int i = 0; i < c.numStickers; ++i)
			if (faceColor(c.stickers[i].normal) != c.stickers[i].color)
				return false;
	return true;
}

} // namespace rubik
