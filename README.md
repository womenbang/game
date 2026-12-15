# 午夜失物招領 ｜ 最後一次叫號

白沙站即將停駛。在午夜前問完十八位來客，查清六件失物的去向。劇本與美術來自 HuamHuam-Lin 的 [HUAM 分支](https://github.com/womenbang/game/tree/27dab01a07c8094b350b4246e03437cbeb7d008e)。

## Windows 試玩

已建置的工作區可直接雙擊 `play.cmd`，或使用 Godot 4.8 標準版開啟 `project.godot` 後按 F5。場景的節點由 C 擴充在執行時建立。編輯器內只會看到根節點。

1. 交班後叫號。左側可以追問，右側可翻文件、領物單和登記卡。只有叫下一號才會推進時間。
2. 點桌上的失物查看細節。看完相關特徵或回條，就能向來客出示。點登記卡可以叫回先前的來客。
3. 每件失物可各釘一項實物特徵和一份文件或口供。桌面上的牌是現掛號碼，檢查頁的試掛只會更新領物單筆記。
4. 在領物單選號碼或暫留。第 18 號到場後才可結案。確認送出才會揭曉結果。

這版以文字呈現音效與廣播，沒有音軌或存檔。關閉視窗即結束本局。

## 建置與測試

需要 Windows x86-64、Godot 4.8 標準版與 MSYS2 UCRT64 GCC。先關閉使用本專案 DLL 的遊戲和編輯器。從專案根目錄執行以下 PowerShell 指令。

```powershell
.\build.ps1 -Test
.\play.cmd
```

腳本預設尋找下載資料夾中的 Godot 4.8 和 `C:\msys64\ucrt64\bin\gcc.exe`。若工具安裝在其他位置，可設定 `$env:GODOT` 為 Godot 執行檔的完整路徑，並用 `-Gcc` 指定編譯器。日常編譯可省略 `-Test`。編譯時由本機 Godot 產生介面標頭，不必安裝 C++ 綁定。

- `src/game.c` 和 `src/story.inc` 負責規則、台詞與結案。
- `src/godot.c` 負責 GDExtension 介面、節點生命週期和訊號。標準單精度版本適用。
- `src/ui.c` 負責畫面、道具與互動。原始解析度為 1344 × 756。
- `tests/test_game.c` 驗證登記、證據、改判、核對與尾聲。`tests/smoke.inc` 透過 Godot 按鈕訊號走完一局，測試結束後重新編譯一般版。

完整驗收情境、測試範圍與失敗處理方式見 [`TESTS.md`](TESTS.md)。在 Windows 開發環境執行 `build.ps1 -Test` 會先跑規則測試，再以 Godot headless 模式跑按鈕訊號整合測試，最後建置並啟動一般版專案。
