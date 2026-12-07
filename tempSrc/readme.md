# FRC-UT MIMO AArch64 Linux static SDK

這是一份與 `ck-algorithm` 原始碼完全分離、提供給韌體團隊使用的靜態 SDK。
套件只包含公開標頭、預先編譯的 AArch64 Linux 靜態庫、控制器參數與
FRC-UT MIMO 範例，不包含演算法實作原始碼，也不需要 cklib 的 `.so` 或 DLL。

## 內容

```text
frc_ut_mimo_sdk/
|-- CMakeLists.txt
|-- README.md
|-- cmake/
|   `-- aarch64-linux-gnu.cmake
|-- include/cklib/                 cklib 公開 API headers
|-- lib/
|   |-- libck.a                    FRC-UT 演算法靜態庫
|   `-- libck_interface.a          共用 controller API 靜態庫
|-- config/
|   `-- frc_ut_mimo_controller.json
`-- src/
    `-- frc_ut_mimo_example.c
```

範例只直接 include `<cklib/cklib.h>`，但它是 umbrella header，內部仍會
include 其他公開標頭。因此交付時要保留完整的 `include/cklib` 目錄，不能只
留下單一 `cklib.h`。

## 在 Windows 主機交叉編譯

先安裝 ARM GNU Toolchain（`aarch64-none-linux-gnu`）與 Ninja，並設定工具鏈：

```powershell
$env:ARM_GNU_TOOLCHAIN_ROOT = 'D:\Arm\GNU Toolchain mingw-w64-x86_64-aarch64-none-linux-gnu'
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  '-DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-linux-gnu.cmake'
cmake --build build
```

輸出位於：

```text
build/bin/frc_ut_mimo_example
build/bin/frc_ut_mimo_controller.json
```

`libck.a` 與 `libck_interface.a` 已連進 `frc_ut_mimo_example`，目標機不必再放
`libck.so` 或 `libck_interface.so`。產物是 AArch64 Linux ELF，不能在 Windows
直接執行；它仍使用目標 Linux 系統的標準 C runtime 與 math library。

## 在目標機執行

執行 600 個 100 ms 控制週期：

```sh
./frc_ut_mimo_example frc_ut_mimo_controller.json 60 600
```

持續執行直到 Ctrl+C：

```sh
./frc_ut_mimo_example frc_ut_mimo_controller.json 60 0
```

## 韌體整合位置

目前 `read_process_values()` 與 `write_manipulated_values()` 使用範例內建熱模型，
所以不接機台也能展示即時控制流程。實機整合時，韌體團隊只需把這兩個函式
接到實際 PV/MV I/O，並視 RTOS／平台需要替換 `monotonic_time_seconds()` 與
`wait_until_monotonic()`；FRC-UT 建立、讀取 JSON 參數及控制步驟不需改變。

控制器 JSON 是執行期參數檔，刻意沒有包入執行檔，方便日後調參而不需重新
編譯。若產品要求真正只部署單一檔案，需再把參數改為韌體內建資料或由設備
參數區載入。

`w1`、`w1_inv`、`w2` 都是必要參數。範例會直接讀取調參結果中的 `w1_inv`
並交給 FRC-UT，不會在執行期自行計算反矩陣。
