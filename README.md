# 俄羅斯方塊

使用 C++17 與 SFML 3.1.0 製作的俄羅斯方塊。main 分支為單人四模式穩定版；含區網 TCP 雙人對戰的版本位於 eature 分支。

## 開始遊玩

### 方式一：下載免編譯可攜式版本（建議）
前往本儲存庫的 **GitHub Releases** 下載 Windows 可攜式壓縮檔，解壓縮後直接雙擊 tetris.exe 或	dist/tetris.exe 即可遊玩，不需額外安裝編譯器或 SFML。

### 方式二：從原始碼建置（play.bat）
在檔案總管雙擊專案根目錄的 **play.bat**（強制重新編譯可執行 play.bat --rebuild）。啟動器會自動偵測本機 UCRT64 g++（依序檢查 %LOCALAPPDATA%\C++\ucrt64\bin、C:\msys64\ucrt64\bin 與系統 PATH）編譯並開啟遊戲。

本機建置需要：
- MSYS2 / UCRT64 g++（支援 C++17）
- SFML 3（含 Graphics、Window、System 元件）

亦可使用 CMake（3.24 以上）搭配 CMakeLists.txt 建置。已編譯的執行檔輸出於忽略追蹤的 uild\play\Release 資料夾。

## 視窗縮放與介面

視窗可自由調整大小；遊戲以 800×720 的固定座標繪製，縮放時維持原始比例，較寬或較高的空間會以黑邊補齊，不會拉伸棋盤、方塊或文字。暫停與結算遮罩依遊戲視圖範圍繪製，縮放後仍會完整覆蓋遊戲畫面。

## 遊戲模式

- **Marathon**：無盡模式，每消除 10 行升級並加快速度。
- **Sprint**：先消除 40 行獲勝。
- **Ultra**：在 120 秒內盡量取得高分。
- **Item Survival**：每 18 秒升起一行垃圾，消行可取得道具。
- **Versus Battle (TCP)**：雙人區網對戰模式（位於 eature 分支，亦提供於 GitHub Releases 可攜式版本）。

主選單按 Enter 後，以方向鍵選擇模式，再按 Enter 開始。

## 操作方式

| 動作 | 按鍵 |
| --- | --- |
| 左右移動 | ← / → 或 A / D（按住可連續移動） |
| 軟降 | ↓ 或 S（按住可連續軟降） |
| 硬降 | Space |
| 順時針旋轉 | ↑ 或 X |
| 逆時針旋轉 | Z |
| 暫存方塊 | C（每顆方塊一次） |
| 使用道具 | E（Item Survival） |
| 暫停／繼續 | P 或 Esc |
| 重新開始 | 結算畫面按 R 或 Enter |

Item Survival 道具包含消除底部兩行、重力減半 10 秒，以及消行得分加倍 15 秒。結算畫面按 Esc 可返回模式選單。
