#pragma once

namespace rubik {

// macOS の GLUT はウィンドウを「閉じられない」スタイルで作るので、ばつボタンが無効になっている。
// 作成済みのウィンドウに Closable スタイルを付けて、ばつボタンを押せるようにする。
// (押されたときの処理は glutWMCloseFunc で登録する)
void makeWindowsClosable();

} // namespace rubik
