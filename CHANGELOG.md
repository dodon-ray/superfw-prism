# 更新日志

## 1.0 — SuperFW · Prism（内部构建线 `fwv112`）

第一个完整公开版本。基线：R88-B（SuperFW v0.22 + superfw-fix 兼容线，SuperChis 平台）。

固件 `md5 773023eb865fec3a6725b583279d5ea9`，1,788,928 字节。

### 新增

- **TXT 小说阅读器**（`src/reader.c` / `src/reader.h`）
  - 支持 UTF-8（含 BOM）、GBK/GB2312、UTF-16LE、UTF-16BE。
  - 自动识别：BOM 优先，其次按字节分布（非法 UTF-8 序列比例 / GBK 双字节合法性 / UTF-16 零字节奇偶分布）打分。
  - **按书记忆**：手动改过的编码写入 `/.superfw/reader-enc.txt`（最近 8 本），下次打开直接沿用，不再重复识别。
  - 字号、文字颜色、背景颜色、护眼模式、全屏阅读、底部提示、编码七项菜单。
  - 书签 `/.superfw/bookmark.txt`、续读位置 `/.superfw/lastpos.txt`、显示设置 `/.superfw/reader.cfg`。
  - 4KB 窗口流式读取，21MB 单文件可直接打开。
- **ROM 封面缩略图**（`src/coverart.c` / `src/coverart.h` / `tools/coverart-pack.py`）
  - 从单个包 `/.superfw/covers.pak` 读取，页目录二分 + 索引页二分定位，像素 4KB 批量读。
  - 全异步状态机装载，最多 3 次重试，坏包/缺代码静默降级。
  - 上限 32768 张，单张 ≤136×75，216 色。
  - 离线打包器 `tools/coverart-pack.py`：扫描 `/IMGS/<c0>/<c1>/<CODE>.bmp`，量化、打包、回读校验、原子替换。
- **12 套配色主题**（`src/settings.c` / `src/settings.h`）：`THEME_COUNT` 6 → 12，新增樱花、多巴胺、蜜桃、赛博、薄荷、琥珀、深空、海洋、血月、抹茶等，设置页显示中文名，其余语言界面显示英文名。

### 改动

- **顶栏重做**（`src/menu.c`）：页签统一暗蓝底；图标区后 45° 斜坡收缩（4px）收成 1px 亮缝线；右侧计数器保持满高后对称回升；收缩点随页签数（6/7）在 `x=96 / x=112` 自适应；活动页签保留亮底 + 底部 2px 亮线。
- **工具页精简**：删除与"文件浏览器直接开 .txt"重复的「TXT 小说阅读器」入口，工具页固定 6 项。
- **信息页**：新增副标题 `Prism Edition`；`SUPERFW` LOGO、原作者署名、版本号、许可声明原样保留；`FW_FLAVOUR` 宏未改（卡带头校验用）。
- **配色可读性**：11 套新主题以 GBA 实机（AGS-001 前置光）观感为目标做了提亮与加饱和，并对"近白文字压在亮条上"设亮度上限；复古绿改冷绿、抹茶改暖橄榄，两套色相拉开约 66°，解决撞色。
- **死代码清理**：移除不再生效的 TAB_BG 填充绘制，减少每帧无效写入。

### 游戏适配（随本版本发布）

固件携带的四层适配设施与本节数字均可在仓库内逐项核对，完整清单见 `docs/game-compat.md`：

- 内置补丁库 `res/hackpatches.db`（`HDB2`，revision 76）：**2482 条**记录。
- 精确版本表 `res/rom-patches/menu-remediation-20261109.json`：**796 个 ROM 精确版本**；`upstream-duplicates.json` 另归档 144 条与上游库输出完全相同的记录，不重复入库。
- 携带式精确记录 `src/extra_patches.c`：**5 条**，按 ROM 大小 + 8 偏移采样哈希命中，兜底补丁库匹配不上的改版（宝可梦 白金光 / Monomyth / 水银 等）。
- 代码级兼容配置：**《暗黑破坏神1》GBA 移植版 V1.0 / V1.1** 存档后端替换（V1.0 原位替换 1256 字节 SRAM 后端；V1.1 用 veneer 改三个导出入口，跳到 64KB SRAM 驱动（裸 SRAM 路径取自上游 SuperCard 存档后端，在 SuperChis 上同样可用））+ WAITCNT `0x4317 → 0x4000` 修正。
- **补丁优先级改造**：精确记录命中强制 `Hack 加强`，旧 `.patch` 缓存 / 全局默认策略 / 单 ROM `.config` 均不能覆盖；精确记录带 RTC 时默认开启；旧缓存补丁不得自行指定 scatter 布局。

### 未改动（有意为之）

- 加载器、补丁引擎、存档后端、NOR 逻辑、FatFs 集成：零改动。
- 内置补丁库 `res/hackpatches.db`：原样沿用 R88-B 版本（md5 `70150f32b5b92dd6dae2ba517a290976`），未跨版本替换、未重新生成。
- 字库与码表：原样沿用（`fonts.pack` md5 `7c09b813f690edc14db1a12945e92f13`、`gb2312_tbl.bin` md5 `f1fba8bcaedbe310646cb352fc19e757`）。

### 修复

- 阅读器编码判断：从"一次启发式定生死"改为"BOM → 启发式 → 手动锁定 → 记住"的链路，修掉 UTF-8 书被误判成 UTF-16LE、改回 UTF-8 后换本书再回来又被猜错的问题。
