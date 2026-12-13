#include "Scramble.hpp"

namespace rubik {

std::vector<Move> randomScramble(int length, std::mt19937& rng) {
	std::vector<Move> seq;
	seq.reserve(length);
	int last = -10, beforeLast = -10;
	std::uniform_int_distribution<int> faceDist(0, kNumFaces - 1);
	std::uniform_int_distribution<int> powerDist(1, 3);
	while (static_cast<int>(seq.size()) < length) {
		const int face = faceDist(rng);
		if (face == last)
			continue;
		// 向かい合う面 (U/D, R/L, F/B) が 3 回続くと X Y X = X2 Y になり手数が縮むので禁止
		if (face == beforeLast && (face + 3) % kNumFaces == last)
			continue;
		seq.push_back(makeMove(static_cast<Face>(face), powerDist(rng)));
		beforeLast = last;
		last = face;
	}
	return seq;
}

} // namespace rubik
