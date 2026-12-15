# 源码基底

本仓库有两条基线，按版本区分：

| 版本 | 基线 | 提交 | 构建标识 |
|---|---|---|---|
| 1.0 | R88-B（SuperFW v0.22 + superfw-fix 兼容线） | `4701c4e92a4c2defc91dcbc2924fa468d672727f` | `88000002` |
| **1.1** | **上游 SuperFW v0.24（Classic 树）** | `3868e68b9a2d3993157b56e46836d5b1d2a94b82` | `b1120001` |

1.1 在 v0.24 上还做了这些事：把字库索引宽度改回 12 位（Prism 的 12px 中文块）、`rom_boot.S` 整份取上游后贴回启动 LOGO、`build_resident_menu.py` 的语言数断言改为动态、compact 游戏内菜单回填 `-fno-schedule-insns2`。上游 v0.24 的仓库结构（根目录 Classic / `XMB/` / `Orbit/`）我们只取 Classic。

---

## 上游 v0.24 带来的游戏适配（1.1 起）

- 火纹《最后的承诺》V1.6 汉化（`952ff323`）：TF + NOR 都能呼出快捷菜单
- 《晓之女神＋苍炎的勇者》5.9.8 完结版 3（`f365e95f`）：仅 NOR
- Diablo v0.9.7.8：TF / NOR 都能原生存档，**快捷菜单只有 NOR 侧有**；v0.9.4 维持原样
- Monomyth v1.0 英文 / v1.2 简中：修复跨栈恢复新即时档，旧即时档仍可读
- 绿宝石《Resolute》2.83 常驻菜单、GTA 前进 Beta 的 NOR 菜单：`res/rom-patches/` 里的精确记录
- NOR 只需重刷受影响的那一个游戏；切界面、开关 NOR 兼容模式都不需要重刷

---

## 1.0 的基线：R88-B（SuperFW v0.22）

- 《机战 A－添加战斗汉化和语音 1.4 版》新增 NOR 游戏内菜单适配。
- 《龙珠 GT》汉化版、《西格玛星际传说》v1.2、《战斗弹珠人 B 传说》公测版 v3_89、《换装迷宫 3》完美汉化测试版新增 TF、NOR 菜单适配。
- 《横行霸道·复仇》汉化版新增 TF、NOR 游戏内菜单适配。
- 《宝可梦拉撒路》新增 TF、NOR 游戏内菜单适配。
- 《Quake》GBA 非官方移植原型版新增 TF、NOR 游戏内菜单适配。
- 《危险人物－报复 Payback》欧版补充 TF、NOR 游戏内菜单兼容。
- 《杜皮狗之网球公开赛》欧版、《Global Star Sudoku Fever》美版及欧版补充 TF、NOR 游戏内菜单兼容。
- 《X 战警》《雷曼 4 光明之旅》D 商版补充 TF、NOR 游戏内菜单兼容。
- 《甲虫王国 格莱特斯特冠军之路》日版新增 TF 游戏内菜单适配。
- 《神游 Famicom Mini Collection》未发售简体中文版调整 NOR 菜单返回兼容。
- 《神游之密特罗德 融合》简体版补充 NOR 游戏内菜单适配。
- 《阿斯特堡的恶魔》汉化版调整 NOR 游戏内菜单兼容。
- 《口袋妖怪 绿宝石》美化重制 beta0.1、冰魔计划 3.1、幻影之翼 DP、零、Phantom Wing 调整 NOR 资源兼容。
- 《Famicom Mini》《Classic NES Series》本批精确版本补充 TF、NOR 游戏内菜单兼容，逐版本列于附件 ROM 适配明细。

NOR 重刷范围和构建方式见 README.md。
