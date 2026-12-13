# 致谢与第三方组件

本仓库是 SuperFW 的衍生分支。下列上游项目与组件，版权归各自作者所有，并按各自许可证分发。

## 固件主线

| 组件 | 作者 / 来源 | 说明 | 许可 |
|---|---|---|---|
| SuperFW | David Guillen Fandos（[@davidgf](https://github.com/davidgfnet/superfw)） | 固件主体：菜单、加载器、补丁引擎、游戏内菜单、存档、FatFs 集成等 | GPL-3.0 |
| superfw-fix / R88-B | [moribaka](https://github.com/moribaka/superfw-fix) | SuperChis 兼容层、内置补丁库与大量 ROM 适配记录；本仓库的基线 | GPL-3.0（SuperFW 衍生） |
| SuperChis | [ChisBread](https://github.com/ChisBread/SuperChis) | SuperChis 硬件平台与其固件生态 | 见上游仓库 |
| gba-mgba（SuperChis 调试分支） | [Electr0Whale](https://github.com/Electr0Whale/gba-mgba) | 开发期使用的 headless 模拟器，用于存档验证、回归对比与全部截图；不随本仓库分发 | MPL-2.0（mGBA） |

## 第三方库与资源

| 组件 | 作者 / 来源 | 许可 |
|---|---|---|
| FatFs R0.15 | ChaN（http://elm-chan.org/fsw/ff/） | FatFs 许可（BSD 风格，见 `fatfs/ff.h` 文件头） |
| unscii 字库 | Viznut（http://viznut.fi/unscii/） | GPL（见 `res/fonts/README.md`） |
| GNU Unifont（Hangul 块） | GNU Unifont 项目 | GPLv2+（含字体嵌入例外） |
| Fusion Pixel 12px | Fusion Pixel Font 项目 | SIL Open Font License 1.1 |
| 文泉驿 10pt 点阵 | 文泉驿项目 | GPLv2（含字体嵌入例外） |
| nanoprintf | Charles Nicholson | 公有领域 |
| heapsort | 见源码文件头 | 3-Clause BSD |
| upkr 压缩器 | David Guillen Fandos / exoticorn | 公有领域（见 `tools/upkr.cc` 文件头） |
| apultra 压缩器 | Emmanuel Marty 等 | zlib |
| 金手指格式解析 | 见 `src/cheat_formats/` | MPL-2.0（见同目录 `LICENSE-MPL-2.0.txt`） |

## 随固件打包的第三方模拟器

`emu/` 下是作为独立程序随固件分发的模拟器二进制，版权归各自作者，按各自许可证使用：

- **Goomba Color**（GBC）— https://github.com/EvilJagaGenius/jagoombacolor
- **PocketNES**（NES）— https://www.dwedit.org/gba/pocketnes.php
- **SMSAdvance**（SMS/GG）— https://github.com/FluBBaOfWard/SMSAdvance
- **PCEAdvance**（PCE）— https://github.com/patters-match/pceadvance
- **WasabiGBA**（WS/WSC）— https://github.com/FluBBaOfWard/WasabiGBA
- **NGPGBA**（NGP/NGPC）— https://github.com/FluBBaOfWard/NGPGBA

这些模拟器的源码与许可以上游仓库为准；本仓库只保留可直接使用的二进制，构建时原样打包。

## 本项目（Prism）新增的部分

以下新增代码同样按 **GPL-3.0** 发布，欢迎 fork、提 issue 和 PR：

- 顶栏视觉：统一页签底色、45° 斜坡收缩 + 1px 亮缝线、6/7 页签自适应（`src/menu.c`）。
- 12 套配色主题表与中文名（`src/settings.c`、`src/settings.h`）。
- TXT 小说阅读器：编码自动识别、按书记忆、书签/续读、全屏与护眼（`src/reader.c`、`src/reader.h`）。
- ROM 封面缩略图读取（`src/coverart.c`、`src/coverart.h`）与离线打包器（`tools/coverart-pack.py`）。
- 工具页精简与信息页 `Prism Edition` 副标题（`src/menu.c`）。
- 游戏适配层：携带式精确记录（`src/extra_patches.c`，5 条按采样哈希精确匹配）、《暗黑破坏神1》GBA 移植版 V1.0/V1.1 存档后端替换（`src/builtin_rom_patch.c`、`src/diablo11_driver/`）、补丁优先级策略（精确记录优先于旧 `.patch` 缓存与 `.config`）、精确版本适配表整理（`res/rom-patches/`，796 个 ROM 版本 + 144 条上游重复项归档）。

## 关于封面与 ROM

- 本仓库**不包含任何游戏 ROM**，也不提供下载链接。
- 本仓库**不包含任何游戏封面图**，`covers.pak` 需由使用者用自己的图片离线生成。卡带封面版权归原厂商/原设计者，请只在合法持有的副本范围内使用。
