# 午夜失物招領 ｜ 最後一次叫號

**[▶ 直接在瀏覽器試玩](https://womenbang.github.io/game/)**（免下載、免登入）

白沙站即將停駛。在午夜前問完十八位來客，查清六件失物的去向。劇本與美術來自 HuamHuam-Lin 的 [HUAM 分支](https://github.com/womenbang/game/tree/27dab01a07c8094b350b4246e03437cbeb7d008e)。

## Windows 試玩

已建置的工作區可直接雙擊 `play.cmd`，或使用 Godot 4.8 標準版開啟 `project.godot` 後按 F5。場景的節點由 C 擴充在執行時建立。編輯器內只會看到根節點。

1. 點「開始值班」播放約 40 秒的交班動畫，可按右下角「略過開場」。兩種方式都從 01 號開始。左側可以追問，右側可翻文件、領物單和登記卡。只有叫下一號才會推進時間。
2. 點桌上的失物查看細節。看完相關特徵或回條，就能向來客出示。點登記卡可以叫回先前的來客。
3. 每件失物可各釘一項實物特徵和一份文件或口供。在檢查頁對調 21、22、23 號牌，桌面、領物單和比對頁會同步顯示現掛號碼。桌面上淺綠色的牌代表換過號。每次只保留一對交換，選回其中一件的原號即可還原。
4. 在領物單點「比對」，並排查看同一件失物的三份申報及已發現的特徵。可以叫回補問，或檢查後回到比對頁。換號牌不會改變物主的認領紀錄。
5. 選好認領號碼或暫留，等第 18 號到場就能結案。尾聲由錄音機的去向與玩家的選擇決定。台詞可慢慢讀，錄音與關窗動畫會自動播放。結算單可以逐件查看證據、退件原因或轉送筆記，按「收班」回到標題。

換號時上一位由左側離開，新來客從右側走到窗口。等對話框淡入後即可操作。右上角可開關遊戲音效，字幕會保留。交班員台詞用字幕呈現，舊廣播有錄音。這版沒有背景音樂或存檔，關閉視窗即結束本局。

## 下載 Windows 遊戲

**[⬇ 點此下載 Windows 免安裝版（v1.0.0）](https://github.com/womenbang/game/releases/tag/v1.0.0)**

到 [Releases](https://github.com/womenbang/game/releases) 下載 `MidnightLostAndFound-Windows.zip`，解壓縮後雙擊 `MidnightLostAndFound.exe` 即可遊玩，**不需要安裝 Godot、不需要編譯**。請讓同資料夾中的 `.pck` 與 `.dll` 檔保留在旁邊；它們包含遊戲內容與 C 語言擴充。

## 建置與測試

需要 Windows x86-64、Godot 4.8 標準版與 MSYS2 UCRT64 GCC。先關閉使用本專案 DLL 的遊戲和編輯器。從專案根目錄執行以下 PowerShell 指令。

```powershell
.\build.ps1 -Test
.\play.cmd
```

腳本預設尋找下載資料夾中的 Godot 4.8 和 `C:\msys64\ucrt64\bin\gcc.exe`。若工具安裝在其他位置，可設定 `$env:GODOT` 為 Godot 執行檔的完整路徑，並用 `-Gcc` 指定編譯器。日常編譯可省略 `-Test`。編譯時由本機 Godot 產生介面標頭，不必安裝 C++ 綁定。

- `src/game.c` 和 `src/story.inc` 負責規則、台詞與結案。
- `src/godot.c` 負責 GDExtension 介面、節點生命週期和訊號。標準單精度版本適用。
- `src/ui.c` 負責畫面、道具與互動。原始解析度為 1344 × 756。標題優先使用系統楷體，對話及紙本文字優先使用明體或宋體，依裝置上的字型自動替換。
- `src/opening.inc` 依照 [Emma Lin 的分鏡](https://github.com/womenbang/game/tree/29779565273d9a5483b9bf404d6a9322d91a0cd8) 控制交班、進出場與光影。動畫在引擎內即時播放，`assets/glass.gdshader` 負責窗外雨絲。
- `src/audio.c` 依事件播放 HUAM 的場景、道具與故事音效。三個環境音軌設為循環，其餘單次播放。
- `src/ending.inc` 依 [HUAM 結尾分鏡](https://github.com/womenbang/game/tree/74f80e8ad8470b977e20376f84f9772ed2b8e998) 和 [結尾像素素材包](https://github.com/womenbang/game/commit/0a3529217ecd5ad1fa70bce3848fac4c555f42d7) 實作交班、三種尾聲與結算。字幕依完整錄音的 8.73 秒時間軸顯示。
- `tests/test_game.c` 驗證登記、證據、改判、核對與尾聲。`tests/smoke.inc` 透過 Godot 按鈕訊號分別走完一起聽、照單交還、退件與暫留四條測試路徑，測試結束後重新編譯一般版。

完整驗收情境、測試範圍與失敗處理方式見 [測試計畫](TESTS.md)。

## 劇本與原始素材

- [一夜版劇本](午夜失物招領-一夜版劇本.md)、[開場分鏡](開場動畫.md)、[結算與結尾分鏡](午夜失物招領-結算與結尾動畫腳本.md)
- [像素美術包](midnight_lost_and_found_assets.zip)、[音效包](midnight_lost_and_found_audio.zip)、[結尾素材包](midnight_lost_and_found_ending_assets.zip)
