# 发布到 GitHub 的操作清单

这个目录已经是可直接 `git init` 的仓库：源码、文档、截图、发布二进制、许可、致谢全都就位。

## 1. 仓库信息（复制粘贴用）

- **仓库名**：`superfw-prism`
- **一句话描述（Description）**：
  `仅支持 SuperChis 的 SuperFW 衍生固件：12 套配色、ROM 封面缩略图、带编码记忆的 TXT 小说阅读器`
  英文备选：
  `A SuperFW fork for SuperChis only: 12 colour themes, ROM cover thumbnails, TXT reader with per-book encoding memory.`
- **Topics**：
  `gba` `superfw` `superchis` `flashcart` `homebrew` `firmware` `txt-reader` `theme` `coverart`
- **License**：`GNU General Public License v3.0`
- **Website**：留空即可

## 2. 上传

```bash
cd superfw-prism

git init
git add .
git commit -m "SuperFW · Prism 1.0"

git branch -M main
git remote add origin https://github.com/<你的用户名>/superfw-prism.git
git push -u origin main
```

如果用 GitHub CLI，等价于：

```bash
gh repo create superfw-prism --public \
  --description "SuperChis 上的 SuperFW 衍生固件：12 套配色、ROM 封面缩略图、带编码记忆的 TXT 小说阅读器" \
  --source . --push
```

## 3. 建 Release

- **Tag**：`v1.0.0`
- **Release title**：`SuperFW · Prism 1.0`
- **附件**：上传 `superfw-prism 1.0.zip`（已经打好的发布包，内含 `.fw` / `.gba` / 源码快照 / 6 张截图 / 说明）

Release 正文（直接粘贴）：

```markdown
第一个完整版本。基于 SuperFW v0.22 + R88-B（SuperChis）中文与兼容线。

> **适用硬件：只支持 SuperChis（`BOARD=chis`）。** 本固件按 SuperChis 编，SuperCard SD / Lite、EZ-Flash 等其它卡带机没适配也没验证，不要刷。上游 SuperFW 支持多种 SuperCard 硬件，这里是拿它当基线，不代表覆盖面扩大。

## 游戏适配

这条线的重点不是换皮，是让一堆汉化版/改版/D 商版/非官方移植版能跑起来：

- 内置补丁库 `hackpatches.db`：**2482 条**记录；精确版本表 `menu-remediation-20261109.json`：**796 个 ROM 精确版本**（size + sha256 + quick_id + 8 个采样偏移）。
- 携带式精确记录 `extra_patches.c`：**5 条**，补丁库匹配不上时按采样哈希兜底（宝可梦 白金光 / Monomyth / 水银 等改版，含 RTC 变体）。
- **《暗黑破坏神1》GBA 移植版 V1.0 / V1.1**：老版 Flash 存档后端在 SD 直跑时会往 `0x0E000000` 发命令导致整局白屏，本线把后端整块换成 SRAM（V1.0 原位替换 1256 字节；V1.1 改三个导出入口的 veneer，跳自编译 64KB SRAM 驱动（裸 SRAM 路径取自上游 SuperCard 存档后端，在 SuperChis 上同样可用）），并修正 WAITCNT 写入值。EZ4 版 ROM 不支持。
- **补丁优先级改造**：精确记录命中强制 `Hack 加强`，卡上旧 `.patch` 缓存、全局默认策略、单 ROM `.config` 都顶不掉它；精确记录带 RTC 时默认开启；旧缓存补丁不得自行指定 scatter 布局。修掉"换 ROM 后旧缓存把新 ROM 带歪、进游戏白屏"。
- 重点标题：机战 A 语音 1.4、宝可梦 拉撒路、Quake 原型版、Payback 欧版、Famicom Mini/Classic NES 一批、龙珠 GT、西格玛星际传说 v1.2、战斗弹珠人 B 传说、换装迷宫 3、横行霸道·复仇、X 战警/雷曼 4（D 商版）、甲虫王国、神游 Famicom Mini Collection、神游·密特罗德 融合、阿斯特堡的恶魔、宝可梦改版（白金光/Monomyth/水银/美化重制/冰魔计划/幻影之翼 DP/零/Phantom Wing）。
- 完整清单、匹配优先级与验证方法见 `docs/game-compat.md`。

## 界面层做了什么

- **顶栏重做**：页签统一暗蓝底，图标区后 45° 斜坡收缩成一条 1px 亮缝线；右侧计数器保持满高再对称回升；收缩点随 6/7 个页签自动在 x=96 / x=112 之间切换；活动页签保留亮底 + 底部 2px 亮线。
- **12 套配色**：科技 / 樱花 / 多巴胺 / 蜜桃 / 赛博 / 薄荷 / 复古绿 / 琥珀 / 深空 / 海洋 / 血月 / 抹茶。设置页直接显示中文名，改完点「将设置保存到SD卡」落盘。
- **TXT 小说阅读器**（新模块）：UTF-8 / GBK(GB2312) / UTF-16LE / UTF-16BE，BOM 优先 + 字节分布自动识别；**按书记忆编码**，手动调过一次的书永不再猜；全屏、护眼、字号与配色、书签、续读位置；21MB 单本即点即开。
- **封面缩略图**：从单个 `/.superfw/covers.pak` 读取，页目录二分 + 4KB 批量读，异步装载不卡列表；设置里可开关。**仓库自带一份 2915 张的 `covers/covers.pak`**，发布包里也带一份，下完即用。
- **工具页做减法**：删掉与「文件浏览器直接开 .txt」重复的阅读器入口，工具页固定 6 项。
- **信息页**：新增副标题 `Prism Edition`；`SUPERFW` LOGO、原作者署名、版本号、许可声明原样保留。

## 没有改什么

加载器、补丁引擎、存档后端、NOR 逻辑、FatFs 集成在界面改造阶段零改动；内置补丁库 `res/hackpatches.db` 从 R88-B 版本原样沿用（md5 `70150f32b5b92dd6dae2ba517a290976`），未跨版本替换、未重新生成。

## 文件

- `SuperFW-Prism 1.0.fw` — 刷机用，`md5 773023eb865fec3a6725b583279d5ea9`，1,788,928 B
- `SuperFW-Prism 1.0.gba` — 同一份固件的模拟器封装（md5 同上）
- `superfw-prism 1.0-src.zip` — 本版完整源码快照
- `截图/` — 6 张拼图（12 套主题 × 列表页/设置页、封面缩略图、阅读器）
- `封面包/covers.pak` — 2915 张封面，拷到 SD 卡 `/.superfw/` 直接用

源码仓库可直接构建：`make BOARD=chis -j8`，产物与本 Release 二进制**字节完全一致**。

## 刷入

1. 先把游戏进度转存到 TF 卡。
2. `.fw` 放到 SD 卡根目录。
3. 开机进固件信息页，按住 `Down + B + Start` 解锁升级。
4. 选中 `.fw`，按 `L + R + Up` 刷写，完成后重启。

## 封面缩略图

**直接能用**：把本页附件里的 `封面包/covers.pak`（或仓库里的 `covers/covers.pak`，2915 张）拷到 SD 卡 `/.superfw/covers.pak`，设置里「游戏封面」= 缩略图，选中 ROM 约 0.1 秒出封面。没匹配到的 ROM 只是不显示，不影响功能。

**想自己重做一套**：准备 136×75 以内的 16bpp、top-down BMP，按 `/IMGS/<代码第1位>/<代码第2位>/<CODE>.bmp` 放好，然后：

```bash
python3 tools/coverart-pack.py <卡根目录>
```

生成的 `/.superfw/covers.pak` 放回卡里，设置中「游戏封面」= 缩略图。细节见仓库 `docs/coverart.md`。

## 致谢

**特别感谢 Electr0Whale**：他维护的 mGBA SuperChis 分支能直接模拟 SuperChis 卡带并挂载 SD 卡镜像，本项目的全部回归验证与截图都出自它（12 套主题逐套过、TXT 阅读器 UTF-8/UTF-16LE 样本、封面包装载抓图）；他的 SuperChis 固件实现也是我们做存档后端与卡带识别适配时的行为对照参考。

其余上游：davidgf（SuperFW）、moribaka（superfw-fix / R88-B）、ChisBread（SuperChis）。第三方组件许可见仓库 `CREDITS.md`。

GPL-3.0。不含任何 ROM，也不含版权封面素材。
```

## 4. 发布前检查

- [ ] 仓库里没有 ROM、`.gba` 游戏、`.sav`（`covers/covers.pak` 是刻意附带的封面图，仅有封面）
- [ ] `docs/screenshots/` 只有自己的实机截图（不含别人的封面素材特写以外的版权图）
- [ ] `LICENSE` 是 GPL-3.0 原文，`CREDITS.md` 里上游链接可点
- [ ] `dist/SHA256SUMS` 与 `dist/` 里两个二进制对得上
- [ ] Release 附件就是 `superfw-prism 1.0.zip`，不是旧版包

## 5. 之后想发新版

1. 改代码 → `make BOARD=chis` 确认能编；
2. 更新 `CHANGELOG.md`（新版本置顶，写清改了/没改什么）；
3. 更新 `README.md` 顶部版本号与「版本与指纹」表；
4. 重新出截图 → `docs/screenshots/`；
5. `dist/` 换新二进制 + 重算 `SHA256SUMS`；
6. 打 tag `v1.1.0`，写 Release，附件换成新包。
