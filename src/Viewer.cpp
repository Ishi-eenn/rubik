#include "Viewer.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

// ウィンドウのばつボタンで閉じたときに呼ばれる glutWMCloseFunc は
// macOS の GLUT と freeglut の拡張にだけある
#ifdef __APPLE__
#include <GLUT/glut.h>
#include "MacWindow.hpp"
#define RUBIK_HAS_WM_CLOSE 1
#elif __has_include(<GL/freeglut.h>)
#include <GL/freeglut.h>
#define RUBIK_HAS_WM_CLOSE 1
#else
#include <GL/glut.h>
#endif

#include "CubeModel.hpp"
#include "CubieCube.hpp"
#include "Explain.hpp"

namespace rubik {

namespace {

// ------------------------------------------------------------------ 定数

constexpr double kScrambleMoveMs = 140;
constexpr double kSolveMoveMs = 450;
constexpr double kPauseBetweenMs = 900;
constexpr float kCubieHalf = 0.48f;   // 本体 (黒) の半径
constexpr float kStickerHalf = 0.40f; // ステッカーの半径
constexpr float kStickerLift = 0.485f;
void* const kFont = GLUT_BITMAP_HELVETICA_18;

// ------------------------------------------------------------------ 状態

struct Step {
	Move move;
	bool scramble;
};

struct State {
	CubeModel model;
	CubieCube cubie; // 進み具合のカウンター用 (model と同じ手を適用する)
	std::vector<Step> steps;
	size_t scrambleCount = 0;
	size_t solutionCount = 0;
	std::vector<SolutionStep> plan; // 解法のステップ分け (手の区切り・指標)
	std::vector<size_t> planStart;  // 各ステップの最初の手 (steps の添字)
	bool pocket = false;            // 2x2x2: コーナーだけを 2x2 の大きさで描く
	size_t index = 0;       // 次に (または現在) 回す手
	double progress = 0;    // 現在の手の進み具合 0..1
	double waitMs = 0;
	bool paused = false;
	bool stepOnce = false;
	double speed = 1.0;

	float yaw = -35.f, pitch = 28.f;
	bool dragging = false;
	int dragX = 0, dragY = 0;
	int lastTime = 0;
	int width = 900, height = 700;
};

State g;

void restart() {
	g.model = CubeModel();
	g.cubie = CubieCube::solved();
	g.index = 0;
	g.progress = 0;
	g.waitMs = kPauseBetweenMs;
}

// ------------------------------------------------------------------ 描画

void setColor(Color c) {
	switch (c) {
	case Color::White: glColor3f(0.95f, 0.95f, 0.95f); break;
	case Color::Yellow: glColor3f(1.0f, 0.84f, 0.0f); break;
	case Color::Green: glColor3f(0.0f, 0.62f, 0.33f); break;
	case Color::Blue: glColor3f(0.0f, 0.32f, 0.73f); break;
	case Color::Red: glColor3f(0.77f, 0.08f, 0.12f); break;
	case Color::Orange: glColor3f(1.0f, 0.45f, 0.0f); break;
	}
}

// 中心 c, 外向き法線 n, 半径 h の正方形
void drawSquare(float cx, float cy, float cz, Vec3i n, float h) {
	float u[3] = {0, 0, 0}, v[3] = {0, 0, 0};
	if (n.x) { u[1] = h; v[2] = h; }
	else if (n.y) { u[0] = h; v[2] = h; }
	else { u[0] = h; v[1] = h; }
	glNormal3f(static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z));
	glVertex3f(cx - u[0] - v[0], cy - u[1] - v[1], cz - u[2] - v[2]);
	glVertex3f(cx + u[0] - v[0], cy + u[1] - v[1], cz + u[2] - v[2]);
	glVertex3f(cx + u[0] + v[0], cy + u[1] + v[1], cz + u[2] + v[2]);
	glVertex3f(cx - u[0] + v[0], cy - u[1] + v[1], cz - u[2] + v[2]);
}

void drawCubie(const Cubie& c) {
	// 2x2x2 はコーナーだけを中心に寄せて描く (位置 ±1 -> ±0.5 でちょうど隙間なく並ぶ)
	const float scale = g.pocket ? 0.5f : 1.f;
	const float px = static_cast<float>(c.pos.x) * scale;
	const float py = static_cast<float>(c.pos.y) * scale;
	const float pz = static_cast<float>(c.pos.z) * scale;
	static const Vec3i kFaces[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
	                                {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
	glBegin(GL_QUADS);
	glColor3f(0.06f, 0.06f, 0.06f);
	for (const Vec3i& n : kFaces)
		drawSquare(px + n.x * kCubieHalf, py + n.y * kCubieHalf,
		           pz + n.z * kCubieHalf, n, kCubieHalf);
	for (int i = 0; i < c.numStickers; ++i) {
		const Vec3i n = c.stickers[i].normal;
		setColor(c.stickers[i].color);
		drawSquare(px + n.x * kStickerLift, py + n.y * kStickerLift,
		           pz + n.z * kStickerLift, n, kStickerHalf);
	}
	glEnd();
}

void drawCube() {
	const bool animating = g.index < g.steps.size() && g.progress > 0;
	MoveGeometry geo{0, 0, 0};
	if (animating)
		geo = moveGeometry(g.steps[g.index].move);

	for (const Cubie& c : g.model.cubies()) {
		if (g.pocket && c.numStickers != 3)
			continue;
		if (animating && CubeModel::inLayer(c, geo)) {
			glPushMatrix();
			const float angle = static_cast<float>(90.0 * geo.quarterTurns * g.progress);
			glRotatef(angle, geo.axis == 0 ? 1.f : 0.f, geo.axis == 1 ? 1.f : 0.f,
			          geo.axis == 2 ? 1.f : 0.f);
			drawCubie(c);
			glPopMatrix();
		} else {
			drawCubie(c);
		}
	}
}

int textWidth(const std::string& s) {
	int w = 0;
	for (char ch : s)
		w += glutBitmapWidth(kFont, ch);
	return w;
}

void drawText(int x, int y, const std::string& s) {
	glRasterPos2i(x, y);
	for (char ch : s)
		glutBitmapCharacter(kFont, ch);
}

// 手順を 1 手ずつ色分けして表示 (済み: 灰, 現在: 黄, 未: 白)。幅を超えたら折り返す
// ステップの境目 (separators に含まれる手の前) に区切り "|" を入れる
int drawSequence(int x, int y, size_t from, size_t to,
                 const std::vector<size_t>& separators) {
	const int lineHeight = 24;
	int cx = x;
	for (size_t i = from; i < to; ++i) {
		bool sep = false;
		for (size_t s : separators)
			sep = sep || s == i;
		if (sep && i != from) {
			glColor3f(0.35f, 0.75f, 1.0f);
			drawText(cx, y, "| ");
			cx += textWidth("| ");
		}
		const std::string tok = toString(g.steps[i].move) + " ";
		const int w = textWidth(tok);
		if (cx + w > g.width - x) {
			cx = x;
			y -= lineHeight;
		}
		if (i < g.index)
			glColor3f(0.45f, 0.45f, 0.5f);
		else if (i == g.index)
			glColor3f(1.0f, 0.85f, 0.2f);
		else
			glColor3f(0.92f, 0.92f, 0.95f);
		drawText(cx, y, tok);
		cx += w;
	}
	return y;
}

void drawOverlay() {
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(0, g.width, 0, g.height, -1, 1);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	glDisable(GL_LIGHTING);
	glDisable(GL_DEPTH_TEST);

	const bool inScramble = g.index < g.scrambleCount;
	const bool done = g.index >= g.steps.size();

	// 今どのステップか (空のステップは飛ばす)
	size_t cur = 0;
	for (size_t k = 0; k < g.plan.size(); ++k)
		if (g.planStart[k] <= g.index && !g.plan[k].moves.empty())
			cur = k;
	const size_t nSteps = g.plan.size();

	std::string status;
	if (inScramble)
		status = "Scramble  " + std::to_string(g.index + 1) + " / " +
		         std::to_string(g.scrambleCount);
	else if (!done) {
		status = "Solve  " + std::to_string(g.index - g.scrambleCount + 1) + " / " +
		         std::to_string(g.solutionCount) + "     ";
		if (nSteps > 1)
			status += "Step " + std::to_string(cur + 1) + "/" + std::to_string(nSteps) +
			          ": " + g.plan[cur].title + "  ";
		status += "(" + g.plan[cur].moveset + ")";
	} else {
		status = "Solved in " + std::to_string(g.solutionCount) + " moves";
		if (nSteps > 1) {
			status += "  (";
			for (size_t k = 0; k < nSteps; ++k)
				status += (k ? " + " : "") + std::to_string(g.plan[k].moves.size());
			status += ")";
		}
	}
	if (g.paused)
		status += "   [PAUSED]";
	char speed[32];
	std::snprintf(speed, sizeof speed, "   speed x%.2g", g.speed);
	status += speed;

	glColor3f(1, 1, 1);
	drawText(20, g.height - 32, status);
	if (inScramble)
		drawSequence(20, g.height - 60, 0, g.scrambleCount, {});
	else
		drawSequence(20, g.height - 60, g.scrambleCount, g.steps.size(), g.planStart);

	// 進み具合のカウンター: 今のステップの指標を表示。満たしたら緑
	if (!inScramble && !g.plan.empty()) {
		const Progress p = measure(g.cubie);
		const std::vector<Metric>& ms =
		    done ? g.plan.back().metrics : g.plan[cur].metrics;
		int x = 20;
		for (Metric m : ms) {
			const MetricInfo& info = metricInfo(m);
			const int value = metricValue(p, m);
			const std::string s = std::string(info.label) + " " + std::to_string(value) +
			                      "/" + std::to_string(info.max) + "     ";
			if (value == info.max)
				glColor3f(0.4f, 0.9f, 0.5f);
			else
				glColor3f(0.95f, 0.95f, 0.95f);
			drawText(x, 54, s);
			x += textWidth(s);
		}
	}

	glColor3f(0.6f, 0.6f, 0.65f);
	drawText(20, 20, "[space] pause   [n] step   [r] restart   [+/-] speed   "
	                 "[drag] rotate   [q] quit");

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
}

// ------------------------------------------------------------------ GLUT コールバック

void onDisplay() {
	glClearColor(0.13f, 0.14f, 0.17f, 1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(35.0, static_cast<double>(g.width) / g.height, 0.1, 100.0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	// 光源は視点に固定 (ビュー回転の前に設定)
	const GLfloat lightPos[] = {0.4f, 0.8f, 1.0f, 0.0f};
	glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

	glTranslatef(0, -0.2f, g.pocket ? -8.f : -11.f);
	glRotatef(g.pitch, 1, 0, 0);
	glRotatef(g.yaw, 0, 1, 0);
	drawCube();
	drawOverlay();

	glutSwapBuffers();
}

void onReshape(int w, int h) {
	g.width = w;
	g.height = h > 0 ? h : 1;
	glViewport(0, 0, w, g.height);
}

void update(double dt) {
	if (g.index >= g.steps.size())
		return;
	if (g.paused && !g.stepOnce)
		return;
	if (g.waitMs > 0) {
		g.waitMs -= dt;
		return;
	}
	const Step& s = g.steps[g.index];
	double duration = (s.scramble ? kScrambleMoveMs : kSolveMoveMs) / g.speed;
	if (movePower(s.move) == 2)
		duration *= 1.4;
	g.progress += dt / duration;
	if (g.progress >= 1.0) {
		g.model.apply(s.move);
		g.cubie.apply(s.move);
		++g.index;
		g.progress = 0;
		g.stepOnce = false;
		if (g.index == g.scrambleCount)
			g.waitMs = kPauseBetweenMs;
	}
}

void onTimer(int) {
	const int now = glutGet(GLUT_ELAPSED_TIME);
	update(now - g.lastTime);
	g.lastTime = now;
	glutPostRedisplay();
	glutTimerFunc(16, onTimer, 0);
}

void onKeyboard(unsigned char key, int, int) {
	switch (key) {
	case 27:
	case 'q': std::exit(0);
	case ' ': g.paused = !g.paused; break;
	case 'n':
		g.paused = true;
		g.stepOnce = true;
		g.waitMs = 0;
		break;
	case 'r': restart(); break;
	case '+':
	case '=':
		if (g.speed < 8) g.speed *= 1.5;
		break;
	case '-':
		if (g.speed > 0.2) g.speed /= 1.5;
		break;
	default: break;
	}
}

void onClose() { std::exit(0); }

void onMouse(int button, int state, int x, int y) {
	if (button != GLUT_LEFT_BUTTON)
		return;
	g.dragging = state == GLUT_DOWN;
	g.dragX = x;
	g.dragY = y;
}

void onMotion(int x, int y) {
	if (!g.dragging)
		return;
	g.yaw += (x - g.dragX) * 0.5f;
	g.pitch += (y - g.dragY) * 0.5f;
	if (g.pitch > 89) g.pitch = 89;
	if (g.pitch < -89) g.pitch = -89;
	g.dragX = x;
	g.dragY = y;
}

} // namespace

void runViewer(int* argc, char** argv, const std::vector<Move>& scramble,
               const std::vector<Move>& solution,
               const std::vector<SolutionStep>& plan, bool pocket) {
	g.plan = plan;
	g.pocket = pocket;
	size_t at = scramble.size();
	for (const SolutionStep& st : plan) {
		g.planStart.push_back(at);
		at += st.moves.size();
	}
	for (Move m : scramble)
		g.steps.push_back({m, true});
	for (Move m : solution)
		g.steps.push_back({m, false});
	g.scrambleCount = scramble.size();
	g.solutionCount = solution.size();
	restart();

	glutInit(argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
	glutInitWindowSize(g.width, g.height);
	glutCreateWindow("rubik");
#ifdef __APPLE__
	makeWindowsClosable();
#endif

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);
	glEnable(GL_LIGHTING);
	glEnable(GL_LIGHT0);
	glEnable(GL_COLOR_MATERIAL);
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	const GLfloat ambient[] = {0.45f, 0.45f, 0.45f, 1};
	const GLfloat diffuse[] = {0.65f, 0.65f, 0.65f, 1};
	glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);

	glutDisplayFunc(onDisplay);
	glutReshapeFunc(onReshape);
	glutKeyboardFunc(onKeyboard);
	glutMouseFunc(onMouse);
	glutMotionFunc(onMotion);
#ifdef RUBIK_HAS_WM_CLOSE
	glutWMCloseFunc(onClose);
#endif
	g.lastTime = glutGet(GLUT_ELAPSED_TIME);
	glutTimerFunc(16, onTimer, 0);
	glutMainLoop();
	std::exit(0); // macOS の GLUT では glutMainLoop は戻らない
}

} // namespace rubik
