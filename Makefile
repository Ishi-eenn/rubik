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

visual: $(NAME)
	./$(NAME) -v -s -a $(VIS_ALGO) -g $(VIS_LEN) $(VIS_SEED_OPT)

visual-2x2: $(NAME)
	./$(NAME) -v --2x2 -g $(VIS_LEN) $(VIS_SEED_OPT)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(TEST)

re: fclean all

.PHONY: all test leaks demo demo-cli visual visual-2x2 clean fclean re

-include $(LIB_OBJS:.o=.d) $(APP_OBJS:.o=.d) $(TEST_OBJ:.o=.d)


