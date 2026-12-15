# SuperFW · Prism

面向 **SuperChis**（GBA 烧录卡）的 SuperFW 衍生固件：底座是上游 **SuperFW v0.24**，界面外壳与阅读体验是 Prism 自己的——科技风顶栏、12 套可切换配色、ROM 封面缩略图、带编码记忆的 TXT 小说阅读器。

当前版本：**1.1**（底座 SuperFW v0.24，固件信息页显示 `Version 0.24 (b1120001)` + `Prism Edition`）

- 1.0：在 SuperFW v0.22 + R88-B 线上做 Prism 外观层
- 1.1：整棵树升到 **SuperFW v0.24**，Prism 外观层全部保留，补丁库从 2482 条涨到 2489 条

> 本项目不包含任何游戏 ROM，也不提供下载。请只对你合法持有的游戏备份使用本固件。

![主题配色 1/2](docs/screenshots/01_themes_1of2.png)

---

## 目录

- [这是什么](#这是什么)
- [截图](#截图)
- [游戏适配（这条线的核心）](#游戏适配这条线的核心)
- [1.1 改了什么（底座升级）](#11-改了什么底座升级)
- [Prism 改了什么（1.0 起的界面层）](#prism-改了什么10-起的界面层)
- [如何使用](#如何使用)
- [封面缩略图包（covers.pak）](#封面缩略图包coverspak)
- [TXT 小说阅读器](#txt-小说阅读器)
- [从源码构建](#从源码构建)
- [目录结构](#目录结构)
- [版本与指纹](#版本与指纹)
- [兼容性与已知问题](#兼容性与已知问题)
- [致谢](#致谢)
- [许可](#许可)
- [English (short)](#english-short)

---

## 这是什么

[SuperFW](https://github.com/davidgfnet/superfw) 是跑在 GBA 烧录卡上的固件：从 SD 卡浏览 ROM、识别并打游戏补丁、写 NOR、呼出游戏内菜单。它不是模拟器，也不是 ROM 管理器，而是"卡带自己的操作系统"。

> **适用硬件：本仓库的固件只支持 SuperChis（`BOARD=chis`）。** 二进制按 SuperChis 编，别往 SuperCard SD / Lite、EZ-Flash 之类板型上刷——本分支没适配也没验证过，刷了不会正常工作。上游 SuperFW 支持多种 SuperCard 硬件，本仓库只是拿它当基线，不代表覆盖那些硬件。

本仓库是它在 **SuperChis** 上的一个衍生版本，可以理解成三层：

1. **SuperFW v0.24**（davidgf 的固件主体 + moribaka 的 superfw-fix 线，Classic 树）——菜单、加载器、补丁引擎、常驻游戏内菜单、存档、FatFs 集成。
2. **R88-B 中文与兼容线**——SuperChis 兼容层、中文界面、12px 中文字形，以及这条线上积累的汉化/改版 ROM 适配记录；补丁库已并入 v0.24 的 `res/hackpatches.db`（2489 条）。
3. **Prism（本仓库）**——前端体验层 + 一条游戏适配线：顶栏视觉、12 套配色、封面缩略图、TXT 阅读器，以及《暗黑破坏神1》等移植 ROM 的代码级存档修补。不碰补丁匹配规则、不改 NOR 逻辑。

换句话说：**界面是 Prism 自己的，底座补丁与存档能力跟着上游 v0.24 走**；对上上游是"同底 + 换壳"，对 R88-B 是"同一份补丁库 + 多一层界面 + 暗黑那条代码级适配"。

## 截图

全部为上机实拍（mGBA + SuperChis 卡镜像 headless 跑真实固件），2 倍整数放大后拼图。

**12 套主题 · 界面设置页（"主题颜色"一行直接告诉你当前用的是哪套）**

![主题配色 1/2](docs/screenshots/01_themes_settings_1of2.png)
![主题配色 2/2](docs/screenshots/02_themes_settings_2of2.png)

**12 套主题 · 文件列表页（同一套主题下封面缩略图都在，边框跟着主题走）**

![主题缩略图 1/2](docs/screenshots/03_themes_covers_1of2.png)
![主题缩略图 2/2](docs/screenshots/04_themes_covers_2of2.png)

**TXT 小说阅读器（目录 / 打开 / 21MB 大文件 / 菜单 / 全屏）**

![TXT 阅读器](docs/screenshots/05_reader.png)

**页面结构（6/7 页签、全局设置、工具页、信息页、游戏存档类型识别）**

![页面结构](docs/screenshots/06_pages.png)

## 1.1 改了什么（底座升级）

1.1 做的事情只有一件：**把整棵树从 SuperFW v0.22 换到 v0.24**，然后把 Prism 的外观层原样搬过去。外观一行没改，底座换了一代。

上游 v0.24 在 2026-12-14 把仓库拆成三棵独立的树：根目录 Classic、`XMB/`、`Orbit/`。**我们只吃 Classic**——Prism 自己就是一套顶栏 UI，再叠 Orbit 的界面会打架；XMB/Orbit 不跟。

底座 commit：`3868e68b9a2d3993157b56e46836d5b1d2a94b82`（`moribaka/superfw-fix`，Release `superchis-v0.24`），构建参数 `BOARD=chis`。

### 从 v0.24 继承到的东西

| 内容 | 说明 |
| --- | --- |
| 补丁库扩容 | `res/hackpatches.db` 2482 → **2489 条**（383,672 → 384,780 字节，HDB2 rev 76） |
| 双库合并 | `HACK_ENHANCED_2`：官方 `patches.db` 与 `hackpatches.db` 在构建时合并成 `res/hack-enhanced-2.db`，补丁引擎按 SHA 命中，上游称匹配速度提升 2 倍以上 |
| NOR 兼容模式 | 全局设置新增"校验写入内容""慢速 NOR"两项，换界面/开关都不需要重刷 NOR |
| 常驻游戏内菜单 | resident IGM：菜单代码常驻 NOR、从 flash 取指，省出 EWRAM 给游戏；修了 IGM 文本溢出 |
| 启动更快 | 上游实测开机到菜单约快 20% |
| 刷写与 RTC | 修 SuperChis 刷写补丁的 bug、RTC 补丁支持改进 |
| 新的 ROM 侧适配 | `res/rom-patches/`：绿宝石 Resolute 2.83 常驻菜单、Monomyth v1.2 简中、Diablo v0.9.7.8（含 `preservation_alias`）、GTA 前进 Beta 的 NOR 菜单 |

### 上游 v0.24 顺手修好的游戏

- 火纹《最后的承诺》V1.6 汉化（`952ff323`）：TF + NOR 都能呼出快捷菜单；《晓之女神＋苍炎的勇者》5.9.8 完结版 3（`f365e95f`）：仅 NOR
- Diablo v0.9.7.8：TF / NOR 都能原生存档，**快捷菜单只有 NOR 侧有**；v0.9.4 维持原样
- Monomyth v1.0 英文 / v1.2 简中：修复跨栈恢复新即时档，旧即时档仍可读

### 为了搬过去，我们改的四处

1. **字库索引宽度**：我们自己的 12px 中文块用 12 位索引（`FLAG_FW12`），上游 v0.24 的 `font_render.c` 换成了 13 位宽 + NOR 取指路径。把上游整份拿过来后，所有解码点改回 12 位，并保留 `FLAG_FW12` 分支——两套字库同一个渲染器跑。
2. **启动汇编**：`rom_boot.S` 整份取上游（含 SDRAM 检测重构、NDS 判断修复），再把我们的 48×15 启动 LOGO 贴回同一条绘制路径。
3. **语言数**：`tools/build_resident_menu.py` 里写死了 14 种语言的断言，我们只保留 `zh`，改成按生成的头文件动态比对。
4. **构建体积**：compact 游戏内菜单在 GCC 13 下会超 28,388 B 预算，回填 `-fno-schedule-insns2` 后通过（余量 408 B），因此**必须 `make clean` 后整体构建**，增量构建会飘出预算 8 B。

### 验证方式

同一张卡镜像、同一个 ROM，`Prism 1.1`（v0.24 底座）与上游 `SuperChis-v0.24` 原版逐项 A/B：6/7 页签、12 套主题、阅读器、封面、存档类型识别全部一致；Diablo V1.0 在两边都能进标题屏。补丁库是从 v0.24 Release 固件里原样提取再回填的，没有跨版本换库。


## Prism 改了什么（1.0 起的界面层）

这一层从 1.0 起就没变过，1.1 只是跟着新底座重编了一遍。

### 顶栏（`src/menu.c`）

- 页签统一为**同一块暗蓝底**，不再出现"亮一块、黑一块"的分段色。
- 图标区结束处做 **45° 斜坡收缩**（4px 斜坡），收成一条 **1px 亮色缝线**把顶栏与内容区隔开；右侧计数器区域保持满高，再对称斜坡回升。
- 收缩点随页签数量自适应：6 个页签时在 `x=96`，开启"显示最近的ROM"变成 7 个页签时后移到 `x=112`，不会顶到图标。
- 活动页签保留**亮底 + 底部 2px 亮线**，压在那条 1px 缝线上。
- 顺手删掉了一段不再生效的旧 TAB_BG 填充绘制，省下每帧的无效写入。

### 12 套配色主题（`src/settings.c` / `src/settings.h`）

`THEME_COUNT` 从 6 扩到 **12**，每套 7 个色值（面板 / 底 / 文字 / 高亮 / 强调 / 阴影 / 亮线），设置页显示中文名，其余语言界面显示英文名：

| 主题 | 面板 | 底色 | 文字 | 高亮 | 强调 | 阴影 | 亮线 |
|---|---|---|---|---|---|---|---|
| 科技 Nebula（默认） | `0d1a2b` | `060c16` | `d7e6f7` | `18405c` | `2fa8e0` | `2b3f57` | `46d8ff` |
| 樱花 Sakura | `9b275a` | `4b1028` | `ffeef4` | `ad295c` | `ff5296` | `6b384a` | `ffadca` |
| 多巴胺 Dopamine | `471553` | `25082b` | `fff2f9` | `881f74` | `ff52a9` | `693a64` | `ffd36d` |
| 蜜桃 Peach | `933421` | `370f08` | `ffe9dd` | `ac452b` | `ff7e52` | `763f2d` | `ffc8ad` |
| 赛博 Cyber | `1d0d34` | `0a0410` | `d5ffed` | `390f5d` | `1affaf` | `48346f` | `ff66d5` |
| 薄荷 Mint | `144841` | `092521` | `dfffee` | `1e6c5b` | `58f9c1` | `366e61` | `a4ffdf` |
| 复古绿 DMG | `16421f` | `08170d` | `d3ecc6` | `1e6b2b` | `52c93e` | `3f6b45` | `a8f09a` |
| 琥珀 Amber | `4a2a07` | `241503` | `ffeacc` | `723b06` | `ffa92c` | `7b5329` | `ffe3ab` |
| 深空 Violet | `29175d` | `12082c` | `eae6ff` | `422587` | `7a54fd` | `42346f` | `beadff` |
| 海洋 Ocean | `0e3562` | `071e3d` | `d8ebff` | `18558c` | `48b2fe` | `2e5575` | `97d9ff` |
| 血月 Crimson | `49101a` | `24070d` | `ffe2e5` | `7c1322` | `ff4e6c` | `703340` | `ffa2af` |
| 抹茶 Matcha | `464a20` | `232610` | `f5f6dc` | `63682b` | `dbdd72` | `6e7046` | `eff1b0` |

每套的完整色值与「加一套新主题」的改法见 [`docs/themes.md`](docs/themes.md)。

配色不是拍脑袋调的：12 套都以 GBA 实机（AGS-001 反射屏 + 前置光）的观感为目标，把面板 / 强调色按 HSL 做了提亮和加饱和，同时给"近白文字压在亮条上"留了亮度上限，保证选中行还看得清。（本轮验收是在模拟器截图上做的，实机观感如有偏差欢迎提 issue。）复古绿走冷绿、抹茶走暖橄榄，两套色相拉开 66°，不会再长得一样。

### 封面缩略图（`src/coverart.c` + `tools/coverart-pack.py`）

- 文件列表右侧显示当前选中 ROM 的卡带封面，从单个打包文件 `/.superfw/covers.pak` 读取。
- 查找是"页目录二分 + 索引页二分"，像素按 4KB 扇区批量读，**全程异步状态机**，一次只做一个文件操作或一小块读取，滚列表不会卡。
- 包坏了、缺游戏代码、尺寸非法一律静默不显示，不会报错也不会拖慢菜单。
- 设置里「游戏封面」可以开/关（关掉后列表恢复全宽）。

### 工具页做减法（`src/menu.c`）

工具页原来有一个「TXT 小说阅读器」入口，和"在文件浏览器里直接点 .txt"完全重复。本版删掉该入口，工具页固定 6 项：

`SDRAM测试` · `SRAM测试` · `SRAM纽扣电池测试` · `SD卡读取速度测试` · `备份烧录卡闪存` · `擦除NOR`

### 信息页署名（`src/menu.c`）

原来的 `SUPERFW` LOGO、原作者署名、版本号、许可声明**一个都没动**，只在下面加了一行副标题 `Prism Edition`，方便区分这是哪个外壳。内部用来校验卡带头类型的 `FW_FLAVOUR` 宏没有改。

## 游戏适配（这条线的核心）

UI 只是外壳，这条固件真正的价值是**游戏适配**：一堆汉化版、改版、D 商版、非官方移植版，在原版 SuperFW 上不是白屏就是存档丢失，这里能正常进游戏、能呼出菜单、能写档回 SD。完整清单、匹配优先级与验证方法见 [`docs/game-compat.md`](docs/game-compat.md)。

四层设施：

| 层 | 文件 | 规模 |
|---|---|---|
| 内置补丁库 | `res/hackpatches.db`（`HDB2`，383,672 B） | **2482 条**记录 |
| 精确版本表 | `res/rom-patches/menu-remediation-20261109.json` | **796 个 ROM 精确版本**（size + sha256 + `quick_id` + 8 个采样偏移） |
| 携带式精确记录 | `src/extra_patches.c` | **5 条**，按 ROM 大小 + 采样哈希兜底命中 |
| 代码级兼容配置 | `src/builtin_rom_patch.c` + `src/diablo11_driver/` | 《暗黑破坏神1》GBA 移植版 V1.0 / V1.1 存档后端 |

**优先级是本线改的**：携带式精确记录命中就强制 `Hack 加强`，卡上遗留的旧 `.patch` 缓存、全局默认策略、单个 ROM 的 `.config` 都顶不掉它；没命中才按 `补丁引擎`（旧缓存）→ `内置数据库` → 无补丁 的次序降级。精确记录自带 RTC 支持时默认打开 RTC，旧缓存补丁也不再被允许自行指定 scatter 布局。这条改造解决的就是"换了 ROM 之后旧缓存把新 ROM 带歪、进游戏白屏"。

重点标题（完整表见 [`docs/game-compat.md`](docs/game-compat.md)）：

- **机战 A 语音 1.4**（NOR 菜单 + 语音资源）、**宝可梦 拉撒路**、**Quake 原型版**、**Payback 欧版**、**Famicom Mini / Classic NES 一批**（逐版本）
- **龙珠 GT 汉化**、**西格玛星际传说 v1.2**、**战斗弹珠人 B 传说 v3_89**、**换装迷宫 3**、**横行霸道·复仇**
- **X 战警 / 雷曼 4（D 商版）**、**甲虫王国 日版**、**神游 Famicom Mini Collection**、**神游·密特罗德 融合 简中**、**阿斯特堡的恶魔**
- **宝可梦改版**：白金光、Monomyth、水银（本线新增的精确记录）、美化重制 beta0.1、冰魔计划 3.1、幻影之翼 DP、零、Phantom Wing
- **《暗黑破坏神1》GBA 移植版 V1.0 / V1.1**：老版的 Flash 状态机存档后端在 SD 直跑时会往 `0x0E000000` 发命令导致整局白屏，本线把后端整块换成 SRAM（V1.0 原位替换 1256 字节；V1.1 改走三个导出入口的 veneer，跳到自编译的 64KB SRAM 驱动；该驱动取自上游 SuperCard 存档后端的裸 SRAM 路径，在 SuperChis 上同样可用），并修正 WAITCNT 写入值。EZ4 版 ROM 不支持。

**没有换库**：`res/hackpatches.db` 从 R88-B 版本原样提取并校验，md5 `70150f32b5b92dd6dae2ba517a290976`，与基线一致；字库与码表同样未动。Prism 阶段改的是界面与阅读器，不碰补丁匹配、存档后端、NOR 逻辑与 FatFs 集成。

## 如何使用

### 一、刷入真机（仅 SuperChis）

1. 先把你正在玩的游戏进度**转存到 TF 卡**（游戏内菜单 → 写档）。
2. 把 `dist/SuperFW-Prism 1.0.fw` 拷到 SD 卡根目录（或用读卡器直接写进去）。
3. 开机进**固件信息页**，按住 `Down + B + Start` 解锁固件升级。
4. 选中那个 `.fw` 文件，按 `L + R + Up` 开始刷写。
5. 刷完重启。

> 配色索引不会因为换固件而错位，刷完还是你上次选的那套。

### 二、在模拟器里跑

`dist/SuperFW-Prism 1.0.gba` 和 `.fw` 是同一份固件的两种封装（md5 完全一致）。想看到 SD 卡内容，需要能模拟 SuperChis 卡带的 mGBA 分支：

```bash
mgba-headless --cart superchis \
  --sd-image your_card.img --sd-mode writeback \
  --max-frames 600 --screenshot shot.png \
  "SuperFW-Prism 1.0.gba"
```

普通 mGBA 直接拖 `.gba` 进去可以启动界面，但读不到卡内容（没有 SD 卡模拟）。

### 三、换主题

`界面设置` → **主题颜色** → `L / R` 切换 → 选好后按 **「将设置保存到SD卡」**。

不点保存就只是本次运行生效，重启会回到上次保存的那套。

### 四、设置项一览（界面设置页）

| 项 | 说明 |
|---|---|
| 主题颜色 | 12 套配色，中文界面显示中文名 |
| 语言 | 沿用上游语言表，默认简体中文 |
| 显示最近的ROM | 开启后顶栏多一个"最近游戏"页签（6 → 7 个页签，斜坡收缩点自动后移） |
| 文本速度 | 菜单滚动速度 |
| 显示隐藏文件 | 列表是否显示 `.` 开头的文件/目录 |
| 游戏封面 | 缩略图 / 关闭 |
| 按键音效 | 开关 |
| 将设置保存到SD卡 | **不点不落盘** |

### 五、文件放哪

```
SD 卡根目录/
├── ROM 文件（.gba，可放子目录）
├── 小说（.txt，任意目录）
└── .superfw/
    ├── covers.pak        ← 封面缩略图包（仓库自带，见下）
    ├── ui-settings.txt   ← 主题/语言等设置
    ├── reader.cfg        ← 阅读器显示设置
    ├── reader-enc.txt    ← 每本书的编码记忆
    ├── bookmark.txt      ← 书签
    └── lastpos.txt       ← 上次阅读位置
```

## 封面缩略图包（covers.pak）

**仓库自带一份可以直接用的包**：[`covers/covers.pak`](covers/covers.pak)——21 MB、**2915 张**封面，覆盖宝可梦/塞尔达/火纹/马里奥等常见 GBA 卡带。把它拷到 SD 卡 `/.superfw/covers.pak` 就能用；Release 的 `superfw-prism-1.0.zip` 里也放了一份（`封面包/covers.pak`），下完包不用再自己找图。

想按自己的游戏库重做一套，就按下面 4 步离线生成，脚本也在仓库里。

> 封面图版权归各自权利人，本包只用于卡带识别显示，不含任何 ROM；权利人要求可随时下架。

### 1. 准备图片

在 SD 卡根目录建这样的目录树：

```
SD 卡根目录/
└── IMGS/
    └── B/
        └── P/
            ├── BPEE.bmp     ← 游戏代码 BPEE（宝可梦·绿宝石）
            ├── BPRE.bmp     ← 火红
            └── ...
```

规则：

- 目录按**游戏代码前两位**分：`/IMGS/<第1位>/<第2位>/`
- 文件名 = **4 位游戏代码 + `.bmp`**，必须是 8 个字符，例如 `AGSE.bmp`
- **格式：16bpp BMP，且必须是 top-down（`biHeight < 0`）**。Windows 画图/大多数工具默认存 bottom-up（`biHeight > 0`），这样打出来封面会上下颠倒——脚本里的 BMP 读取器按行自上而下走，不看 height 符号。
- **尺寸上限 136×75 像素**，比这大直接报错；常见卡带封面 119×75 或 75×75 都可以，右侧对齐显示。
- 游戏代码从哪里来：ROM 头 `0xAC` 起的 4 个 ASCII 字符，随便用个十六进制编辑器就能看到（绿宝石是 `BPEE`）。

### 2. 打包

```bash
python3 tools/coverart-pack.py /path/to/SD卡根目录
```

脚本会：

- 扫描 `/IMGS/**/*.bmp`，按游戏代码排序去重；
- 用和固件一致的 median-cut 量化成 216 色；
- 写出 `<根目录>/.superfw/covers.pak`，写完后**重新解析校验一遍**再原子替换旧文件；
- 遇到重复代码、尺寸超限、非 16bpp BMP 直接**报错退出，不产生半成品**。

只想先试几个可以加限额：

```bash
python3 tools/coverart-pack.py /path/to/card --limit 20
```

### 3. 包的结构（想自己写生成器的话）

小端；扇区 512 字节：

```
扇区 0            CVPK 全局头（magic/ver/hdrsz/count/epp/pages/dir_off/idx_off/data_off/total）
扇区 1 起         页目录：每个索引页的首个代码键（u32，补零到 512B）
之后              索引页：每页 64 条 { u32 code_key, u32 cover_offset }
之后              封面块：CVR2 头扇区（magic/key/w/h/像素字节数/216 色板/format）
                  + 压缩像素（w*h 字节，索引偏置 20），补零到扇区边界
```

上限 512 页 × 64 条 = **32768 张封面**，单张 ≤136×75。实际读的时候是"页目录二分 → 索引页二分 → 512B 头 + 4KB 像素批读"，一次最多 8 个扇区，所以实测一份 2915 张、约 21MB 的包，滚列表也是秒开。

### 4. 生效

把 `covers.pak` 放在 `/.superfw/` 下，设置里「游戏封面」= **缩略图**。选中 ROM 约 0.1 秒后右侧出封面；没有对应代码的 ROM 只是不显示，不影响任何功能。

更多细节见 [`docs/coverart.md`](docs/coverart.md)。

## TXT 小说阅读器

在**文件浏览器里直接选中 `.txt` 按 A** 就进阅读器——工具页不再有单独入口（那是重复的）。完整按键表、编码策略与落盘文件见 [`docs/reader.md`](docs/reader.md)。

### 支持什么

| 能力 | 说明 |
|---|---|
| 编码 | UTF-8（含 BOM）、GBK/GB2312、UTF-16LE、UTF-16BE |
| 自动识别 | 先看 BOM，再看字节分布（非法 UTF-8 序列比例、GBK 双字节合法性、UTF-16 的零字节奇偶分布）综合判断 |
| **按书记忆** | 你对某本书手动改过编码，下次打开它还是那个编码，**不会再去猜**。记忆写在 `/.superfw/reader-enc.txt`，按"路径哈希 + 编码"存最近 8 本 |
| 翻页 | `L / R`，也可上下调整页内滚动 |
| 菜单 | `A`：字号 / 文字颜色 / 背景颜色 / 护眼模式 / 全屏阅读 / 底部提示 / 编码 |
| 书签 | `Start`，存 `/.superfw/bookmark.txt` |
| 续读 | 关掉再打开自动回到上次位置（`/.superfw/lastpos.txt`） |
| 大文件 | 按 4KB 窗口流式读，21MB 的整本小说进目录即开，不用等 |
| 排版 | 12×16 中文字形，ASCII 变宽；全屏 9 行，带底部提示 7 行 |

### 关于"每本书编码不一样"这件事

这是本阅读器的设计重点。做法是三层：

1. **先信记忆**——开过的书按 `reader-enc.txt` 里的记录直接用，跳过识别；所以你调成 UTF-8 之后，它就是 UTF-8，不会再被猜回去。
2. **没记录才自动识别**——BOM 优先，其次按字节分布打分。
3. **认错了随时改**——`A` 菜单最下面一行「编码」按 `L/R` 切到正确的那项，翻一页即生效并写入记忆。

顺带说明：`自动 UTF-8` / `自动 UTF-16 LE` 这样的字样是给"自动识别出来的结果"做展示，手动锁定后会显示你锁的那个编码。

## 从源码构建

需要 devkitARM（本项目验证用的是 GCC 13.2.1）、GNU Make、Python 3、宿主 C++ 编译器（构建压缩工具用）。

```bash
export PATH=/path/to/devkitARM/bin:$PATH
make BOARD=chis -j8
```

产物：`superfw.fw`（刷机用）与 `superfw.gba`（模拟器用），两者内容一致。

**可复现性**：本仓库当前源码树（`src/` + `res/`）直接构建，得到的固件与本 Release 的发布二进制**字节完全一致**——`md5 05032799540b245e153da40d5db96493`，1,673,216 字节。你可以自己编译一份对比。

**注意必须 clean build**：桌面版游戏内菜单的压缩体积卡在 28,388 B 预算上（GCC 13 下增量构建会飘出 8 B 导致 `build_menu_assets.py` 报 `negative count`），所以：

```bash
make clean && make BOARD=chis -j8
```

## 目录结构

```
src/            固件源码（菜单/主题/阅读器/封面/加载器/补丁引擎/存档/游戏内菜单）
  menu.c          菜单渲染、顶栏、各页面
  settings.c/.h   12 套主题色值、界面设置读写
  reader.c/.h     TXT 阅读器（编码识别与记忆）
  coverart.c/.h   封面缩略图读取与异步装载
res/            补丁库、字库、图标、语言表、补丁记录
emu/            随固件打包的第三方模拟器（GBC/NES/SMS/PCE/WS/NGP）
fatfs/          FatFs 文件系统
tools/          构建脚本、字库/封面/语言表生成脚本
  coverart-pack.py  封面打包器
ldscripts/      链接脚本
docs/           截图、游戏适配清单（game-compat.md）、封面/阅读器/主题说明、上游资料
dist/           本版发布二进制 + SHA256SUMS
```

## 版本与指纹

| 项 | 值 |
|---|---|
| 版本名 | SuperFW · Prism 1.1 |
| 底座 | SuperFW v0.24（Classic 树，`superchis-v0.24`） |
| 固件内显示 | `Version 0.24 (b1120001)` + `Prism Edition` |
| 固件大小 | 1,673,216 B |
| 固件 md5 | `05032799540b245e153da40d5db96493` |
| 固件 sha256 | `9bfa4c1491edb5a163af7adbb8748133aa88ea554f51266856fccbc2e0763c76` |
| 补丁库 `res/hackpatches.db` md5 | `c0f57d0a33eae71e316e235ae7feefd1`（2489 条） |
| 字库 `res/fonts.pack` md5 | `7c09b813f690edc14db1a12945e92f13` |
| 金手指表 `res/cheat_gbk.bin` md5 | `398d85b4bd1b31f94927851c81432a3a` |
| GB2312 码表 md5 | `f1fba8bcaedbe310646cb352fc19e757` |

补丁库用的是 v0.24 Release 里那一份（从固件原样提取后回填），2482 → 2489 条；字库、码表与 1.0 完全一致，证明 Prism 侧没有动过字体。

## 兼容性与已知问题

- **只支持 SuperChis**（`BOARD=chis`）。SuperCard SD / Lite、EZ-Flash 等其它卡带机未适配、未验证，刷上去不保证能起来，不要尝试。
- 32MB ROM 依赖 SuperChis 的 32MB SDRAM。
- 封面包不含任何版权图片；仓库里不带现成 pack。
- 列表里文件名太长时，选中行会跑马灯滚动，截图容易截到半截——这是既有行为，不是 bug。
- 封面宽度不一（75/84/119px 混排）时面板按右侧对齐，左边缘会参差，属预期。
- 首次进某些游戏如果卡里残留全 `0xFF` 的旧 `.sav`，先删掉再新建档。
- 阅读器的自动识别是启发式，遇到极小样本（几百字节、几乎全是 ASCII 的书）仍可能判断成 UTF-16；手动改一次即永久记住。
- **游戏内菜单（IGM）没有实测**：v0.24 的 IGM 热键路径（`L+R+Start`，可在全局设置里改）与上游同版代码逐字节同源，但手头没有带 IGM 补丁的商业 ROM，模拟器里只验证到"游戏能正常启动、呼出条件未触发"，没有验到"按下真能弹出菜单"。实卡请看这一项。
- **"最近游戏"列表只验证到 1 条**：模拟器 harness 不落盘，`/.superfw/recent.txt` 只能靠手工塞进去，塞多行时固件只读到第一行（上游 `SuperChis-v0.24` 原版表现完全相同，属同一份代码）。真机下由固件自己写入的文件是否正常，待实卡确认。
- **SuperChis 的 NOR 相关操作**（写入内容校验、慢速 NOR）在模拟器里只能看到菜单项，没法验真实时序。

## 致谢

这条线能成立靠的是上游：

- **[David Guillen Fandos (@davidgf)](https://github.com/davidgfnet/superfw)** — SuperFW 主体，GPL-3.0。
- **[moribaka](https://github.com/moribaka/superfw-fix)** — superfw-fix / R88-B：SuperChis 兼容层与大规模 ROM 补丁库，本仓库的基线。
- **[ChisBread](https://github.com/ChisBread/SuperChis)** — SuperChis 硬件与固件平台。
- **[Electr0Whale](https://github.com/Electr0Whale/gba-mgba)** — 两件事都得记：
  1. **他维护的 mGBA SuperChis 分支**（直接模拟 SuperChis 卡带、能挂 SD 卡镜像）。本项目**所有回归验证和全部截图**都出自它：12 套配色逐套过一遍、TXT 阅读器的 UTF-8 与 UTF-16LE 两组真实样本、封面包装载后 6 张卡带封面抓图，全靠它 headless 跑出来。
  2. **他的 SuperChis 固件实现**，是我们做存档后端和卡带识别适配时的行为对照参考。
- **FatFs**（ChaN）、**unscii / GNU Unifont / Fusion Pixel / 文泉驿** 字库、**upkr / apultra** 压缩器、随固件分发的各模拟器作者。

第三方组件与许可明细见 [`CREDITS.md`](CREDITS.md)。

### 我们的验证方式

没有真机批测的条件，所以验证链是：

1. 自己造测试卡镜像（`.superfw/` 设置 + 若干 4MB ROM + 几本不同编码的 txt + 真实 `covers.pak`）；
2. 用 mGBA 的 SuperChis 分支 headless 启动固件，SD 卡开 `writeback`，让设置、书签、编码记忆真正落盘；
3. 脚本循环改 `/.superfw/ui-settings.txt` 的 `theme=`，逐套拍列表页与设置页，再走一遍阅读器（打开/翻页/全屏/菜单/自动编码）和封面装载；
4. 拼成 6 张对照图放进 `docs/screenshots/`，每次改动前后逐项比，确认旧问题不复发。

## 许可

本仓库整体按 **GNU General Public License v3.0** 发布（见 [`LICENSE`](LICENSE)）。上游 SuperFW 及其衍生代码版权归原作者；第三方组件（FatFs、字库、模拟器等）保留其原有许可。

## English (short)

**SuperFW · Prism** is a SuperChis-oriented fork of [SuperFW](https://github.com/davidgfnet/superfw), based on upstream **SuperFW v0.24** (Classic tree of `superchis-v0.24`) plus the R88-B Chinese/compat line. It keeps the loader, patch engine, save backends and NOR logic untouched and reworks the shell: a reworked top tab bar (single face colour, 45° ramp + 1px seam, adaptive to 6/7 tabs), 12 selectable colour themes, ROM cover thumbnails from a packed `/.superfw/covers.pak`, and a built-in TXT reader (UTF-8 / GBK / UTF-16LE / UTF-16BE, auto-detect with per-book encoding memory).

Build: `make BOARD=chis -j8` (devkitARM + Python 3 + host C++ compiler). The source tree builds byte-identical to the released binary (`md5 05032799540b245e153da40d5db96493`, 1,673,216 B). **Always `make clean` first** — the compact in-game menu sits 408 B under its 28,388 B budget and incremental builds drift past it. Licensed GPL-3.0. No ROMs or copyrighted cover art are included.
