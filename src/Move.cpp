#include "Move.hpp"

#include <sstream>
#include <stdexcept>

namespace rubik {

namespace {

constexpr char kFaceChars[kNumFaces] = {'U', 'R', 'F', 'D', 'L', 'B'};

int faceFromChar(char c) {
	for (int i = 0; i < kNumFaces; ++i)
		if (kFaceChars[i] == c)
			return i;
	return -1;
}

} // namespace

std::vector<Move> parseSequence(const std::string& s) {
	std::vector<Move> seq;
	std::istringstream iss(s);
	std::string tok;

	while (iss >> tok) {
		int face = faceFromChar(tok[0]);
		if (face < 0 || tok.size() > 2)
			throw std::invalid_argument("invalid move: '" + tok + "'");
		int power = 1;
		if (tok.size() == 2) {
			if (tok[1] == '\'')
				power = 3;
			else if (tok[1] == '2')
				power = 2;
			else
				throw std::invalid_argument("invalid move: '" + tok + "'");
		}
		seq.push_back(makeMove(static_cast<Face>(face), power));
	}
	return seq;
}

std::string toString(Move m) {
	static const char* kSuffix[] = {"", "2", "'"};
	return std::string(1, kFaceChars[static_cast<int>(moveFace(m))]) +
	       kSuffix[movePower(m) - 1];
}

std::string toString(const std::vector<Move>& seq) {
	std::string out;
	for (size_t i = 0; i < seq.size(); ++i) {
		if (i)
			out += ' ';
		out += toString(seq[i]);
	}
	return out;
}

} // namespace rubik
