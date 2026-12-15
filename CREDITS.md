# 致谢与第三方组件

本仓库是 SuperFW 的衍生分支。下列上游项目与组件，版权归各自作者所有，并按各自许可证分发。

## 固件主线

| 组件 | 作者 / 来源 | 说明 | 许可 |
|---|---|---|---|
| SuperFW | David Guillen Fandos（[@davidgf](https://github.com/davidgfnet/superfw)） | 固件主体：菜单、加载器、补丁引擎、游戏内菜单、存档、FatFs 集成等 | GPL-3.0 |
| superfw-fix / R88-B | [moribaka](https://github.com/moribaka/superfw-fix) | SuperChis 兼容层、内置补丁库与大量 ROM 适配记录。1.0 的基线是 R88-B（v0.22 线），**1.1 的基线是它的 `superchis-v0.24`**：补丁库、NOR 兼容模式、常驻游戏内菜单、RTC 与刷写修复都来自这里 | GPL-3.0（SuperFW 衍生） |
| SuperChis | [ChisBread](https://github.com/ChisBread/SuperChis) | SuperChis 硬件平台与其固件生态 | 见上游仓库 |
| gba-mgba（SuperChis 分支） | [Electr0Whale](https://github.com/Electr0Whale/gba-mgba) | 能模拟 SuperChis 卡带并挂载 SD 卡镜像的 mGBA 分支，**没有它这个项目根本没法验证**：SuperChis 的卡带接口、SD 挂载、存档后端时序都靠它跑起来。本仓库 1.0 / 1.1 的全部回归与**全部截图**（headless 抓帧）都出自它——12 套配色逐套验证、TXT 阅读器真实样本、封面包装载、6/7 页签布局、v0.24 与本次固件的 A/B 对照。不随本仓库分发 | MPL-2.0（mGBA） |
| SuperChis 固件实现（行为参考） | [Electr0Whale](https://github.com/Electr0Whale) | 其 SuperChis 固件分支作为卡带识别、存档后端与升级路径的行为对照参考；本项目未复制其代码 | 见上游仓库 |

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
- 本仓库附带的 `covers/covers.pak`（2915 张卡带封面）与 Release 附件里的同名文件，**只包含封面缩略图**，不含任何 ROM 或游戏数据；封面版权归原厂商/原设计者，仅用于卡带识别显示，权利人要求可随时下架。想要自己的封面，用 `tools/coverart-pack.py` 重打一份替换即可。
