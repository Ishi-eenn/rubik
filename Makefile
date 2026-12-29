NAME     := rubik
TEST     := test_cube

CXX      := c++
CXXFLAGS := -Wall -Wextra -Werror -std=c++17 -O2 -Iinclude -DGL_SILENCE_DEPRECATION
DEPFLAGS  = -MMD -MP

ifeq ($(shell uname -s),Darwin)
	GL_LIBS  := -framework OpenGL -framework GLUT -framework Cocoa
	MAC_OBJS  = $(OBJ_DIR)/MacWindow.o
else
	GL_LIBS  := -lGL -lGLU -lglut
	MAC_OBJS :=
endif

SRC_DIR  := src
OBJ_DIR  := obj

LIB_SRCS := $(SRC_DIR)/CubieCube.cpp $(SRC_DIR)/Move.cpp $(SRC_DIR)/Coord.cpp \
            $(SRC_DIR)/Tables.cpp $(SRC_DIR)/Solver.cpp $(SRC_DIR)/CubeModel.cpp \
            $(SRC_DIR)/Explain.cpp $(SRC_DIR)/Scramble.cpp \
            $(SRC_DIR)/Thistlethwaite.cpp $(SRC_DIR)/Pocket.cpp
LIB_OBJS := $(LIB_SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
APP_OBJS := $(OBJ_DIR)/main.o $(OBJ_DIR)/Viewer.o $(MAC_OBJS)
TEST_OBJ := $(OBJ_DIR)/tests/test_cube.o

all: $(NAME)

$(NAME): $(LIB_OBJS) $(APP_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(GL_LIBS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

# macOS のウィンドウ操作 (Objective-C++)
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.mm
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(OBJ_DIR)/tests/%.o: tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(TEST): $(LIB_OBJS) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(TEST)
	./$(TEST)

# メモリリークの確認 (macOS: leaks / Linux: valgrind)
leaks: $(NAME) $(TEST)
	@bash tests/leaks.sh ./$(NAME) ./$(TEST)

# ---------------------------------------------------------------- demo
# make demo                 : 下の demo-cli のあと、3D 表示を開く
# make demo-cli             : ターミナルだけのデモ
# make demo DEMO_N=50 DEMO_LEN=40 DEMO_SEED=7   のように変更できる
#
# 3D 表示だけ (space: 一時停止 / n: 1手ずつ / q: 終了):
# make visual               : 3x3x3 のランダムなスクランブルを解いて表示
# make visual-2x2           : 2x2x2 のランダムなスクランブルを最短で解いて表示
# make visual VIS_LEN=30 VIS_SEED=7 VIS_ALGO=thistlethwaite   のように変更できる
#   (VIS_SEED を空にすると毎回違うスクランブル)

DEMO_MIX  := R2 D' B' D F2 R F2 R2 U L' F2 U' B' L2 R D B' R' B2 L2 F2 L2 R2 U2 D2
DEMO_LEN  ?= 30
DEMO_N    ?= 10
DEMO_SEED ?= 42

VIS_LEN   ?= 25
VIS_SEED  ?=
VIS_ALGO  ?= kociemba
VIS_SEED_OPT = $(if $(VIS_SEED),--seed $(VIS_SEED))

define demo_title
	@printf '\n\033[1;36m== %s ==\033[0m\n' $(1)
endef

demo: demo-cli
	$(call demo_title,"6. 3D 表示 (space: 一時停止 / n: 1手ずつ / q: 終了)")
	./$(NAME) -v -s -g 25 --seed $(DEMO_SEED)

demo-cli: $(NAME)
	$(call demo_title,"1. 課題の例")
	./$(NAME) "F R U2 B' L' D'" | cat -e
	$(call demo_title,"2. 25 手のスクランブルを解く (手数 = wc -w)")
	./$(NAME) "$(DEMO_MIX)"
	./$(NAME) "$(DEMO_MIX)" | wc -w
	$(call demo_title,"3. ランダムな $(DEMO_LEN) 手のスクランブルを $(DEMO_N) 個 (seed $(DEMO_SEED))")
	./$(NAME) -g $(DEMO_LEN) -n $(DEMO_N) --seed $(DEMO_SEED)
	$(call demo_title,"4. エラー処理")
	./$(NAME) "R M U"; echo "exit code: $$?"
	./$(NAME) "R U2'"; echo "exit code: $$?"
	./$(NAME); echo "exit code: $$?"
	$(call demo_title,"5. ステップ分割表示")
	./$(NAME) -s "$(DEMO_MIX)"

# レビュー項目 Error management の確認 (空のスクランブル以外は exit code 1 になる)
test-errors: $(NAME)
	$(call demo_title,"引数なし")
	./$(NAME); echo "exit code: $$?"
	$(call demo_title,"引数が多すぎる")
	./$(NAME) "R U" "F"; echo "exit code: $$?"
	$(call demo_title,"不正な引数")
	./$(NAME) -x "R"; echo "exit code: $$?"
	./$(NAME) -g abc; echo "exit code: $$?"
	$(call demo_title,"不正な手順")
	./$(NAME) "R M U"; echo "exit code: $$?"
	./$(NAME) "R3"; echo "exit code: $$?"
	./$(NAME) "R U2'"; echo "exit code: $$?"
	./$(NAME) "RU"; echo "exit code: $$?"
	$(call demo_title,"空のスクランブル (エラーではなく 0 手)")
	./$(NAME) ""; echo "exit code: $$?"

# レビュー項目 Simple position の確認 (4〜5 手のスクランブルを解いて 3D 表示。q で終了)
# make test-simple SIMPLE_MIX="F R U2 B'"   のように変更できる
SIMPLE_MIX ?= R U F' L2 D

test-simple: $(NAME)
	./$(NAME) -v "$(SIMPLE_MIX)"

# レビュー項目 Complex position の確認 (5〜20 手のスクランブルを解いて 3D 表示。q で終了)
# make test-complex COMPLEX_MIX="..."   のように変更できる
COMPLEX_MIX ?= R F2 R2 U L' F2 U' B' L2 R D B' R' B2 L2 F2 L2 R2 U2 D2

test-complex: $(NAME)
	./$(NAME) -v "$(COMPLEX_MIX)"

# レビュー項目 Random position の確認 (20 手より長いランダムなスクランブルを解いて 3D 表示。q で終了)
# make test-random RANDOM_LEN=40 RANDOM_SEED=7   のように変更できる
#   (RANDOM_SEED を指定しなければ毎回違うスクランブル)
RANDOM_LEN  ?= 30
RANDOM_SEED ?=

test-random: $(NAME)
	./$(NAME) -v -g $(RANDOM_LEN) $(if $(RANDOM_SEED),--seed $(RANDOM_SEED))

# レビュー項目 Performance の確認 (30 手より長いスクランブルを続けて解き、最後の行に平均手数と時間を出す)
# make test-performance PERF_LEN=50 PERF_N=20 PERF_SEED=7   のように変更できる
#   (PERF_SEED を指定しなければ毎回違うスクランブル)
PERF_LEN  ?= 40
PERF_N    ?= 10
PERF_SEED ?=

test-performance: $(NAME)
	./$(NAME) -g $(PERF_LEN) -n $(PERF_N) $(if $(PERF_SEED),--seed $(PERF_SEED))

# レビュー項目 Distance-20 の確認 (最短でも 20 手かかる superflip を解いて 3D 表示。q で終了)
# make test-distance20 D20_TIME=2500   探索時間 (ms) を延ばして、より短い解を探す
# make test-distance20 D20_MIX="..."   別の手順を試す
D20_MIX  ?= U R2 F B R B2 R U2 L B2 R U' D' R2 F R' L B2 U2 F2
D20_TIME ?=

test-distance20: $(NAME)
	./$(NAME) -v $(if $(D20_TIME),-t $(D20_TIME)) "$(D20_MIX)"

visual: $(NAME)
	./$(NAME) -v -s -a $(VIS_ALGO) -g $(VIS_LEN) $(VIS_SEED_OPT)

visual-2x2: $(NAME)
	./$(NAME) -v --2x2 -g $(VIS_LEN) $(VIS_SEED_OPT)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(TEST)

re: fclean all

.PHONY: all test test-errors test-simple test-complex test-random test-performance test-distance20 leaks demo demo-cli visual visual-2x2 clean fclean re

-include $(LIB_OBJS:.o=.d) $(APP_OBJS:.o=.d) $(TEST_OBJ:.o=.d)


