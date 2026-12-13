#!/usr/bin/env bash
#
# mkfw.sh —— 新线唯一的构建入口
#
#   用法: tools/mkfw.sh <tag|commit> [--trace] [--pack]
#
# 做的事（顺序固定，任何一步失败就中止）：
#   1. 从 git 里按 tag 导出源码（不是从工作区拷贝，保证基线不可变）
#   2. 构建（BOARD=chis），可选 TRACE=1
#   3. 记录产物 md5 / 体积 / IWRAM / EWRAM / 资源指纹
#   4. 与上一个 tag 做逐文件 diff，生成变更清单
#
# 产物落在 <仓库>/out/<tag>/（可用 OUT_DIR 覆盖），工作区不会被污染。
#
set -euo pipefail

REF=${1:?用法: tools/mkfw.sh <tag|commit> [--trace]}
MODE=${2:-}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
# 工具链：优先用环境变量 TOOLCHAIN 指定的目录，其次 devkitPro 默认安装路径。
if [ -n "${TOOLCHAIN:-}" ] && [ -d "$TOOLCHAIN/bin" ]; then
  export PATH="$TOOLCHAIN/bin:$PATH"
elif [ -d /opt/devkitpro/devkitARM/bin ]; then
  export PATH="/opt/devkitpro/devkitARM/bin:$PATH"
fi

SUFFIX=""
MAKEARGS=""
if [ "$MODE" = "--trace" ]; then
  SUFFIX="-trace"
  MAKEARGS="TRACE=1"
fi

OUT=${OUT_DIR:-$ROOT/out}/${REF}${SUFFIX}
rm -rf "$OUT"
mkdir -p "$OUT/tree"

echo "[1/4] 导出源码 $REF"
git -C "$ROOT" archive "$REF" | tar -x -C "$OUT/tree"

echo "[2/4] 构建 (BOARD=chis ${MAKEARGS})"
make -C "$OUT/tree" BOARD=chis -j8 $MAKEARGS > "$OUT/build.log" 2>&1 || {
  echo "构建失败，最后 30 行："; tail -30 "$OUT/build.log"; exit 1;
}

echo "[3/4] 指纹"
{
  echo "版本        ${REF}${SUFFIX}"
  echo "commit      $(git -C "$ROOT" rev-parse "$REF")"
  echo "源码树 md5  $(cd "$OUT/tree" && git -C "$ROOT" ls-tree -r "$REF" | md5sum | cut -d' ' -f1)"
  echo "产物        $(stat -c%s "$OUT/tree/superfw.fw") 字节"
  echo "产物 md5    $(md5sum "$OUT/tree/superfw.fw" | cut -d' ' -f1)"
  echo "产物 sha256 $(sha256sum "$OUT/tree/superfw.fw" | cut -d' ' -f1)"
  grep -E "IWRAM:|EWRAM:" "$OUT/build.log" | tail -2
  echo "--- 资源 ---"
  for f in res/hackpatches.db res/fonts.pack res/fonts-ext.pack; do
    [ -f "$OUT/tree/$f" ] && echo "$f  $(stat -c%s "$OUT/tree/$f")  $(md5sum "$OUT/tree/$f" | cut -d' ' -f1)"
  done
} > "$OUT/指纹.txt"
cat "$OUT/指纹.txt"

echo "[4/4] 变更清单（相对上一 tag）"
PREV=$(git -C "$ROOT" describe --tags --abbrev=0 "$REF^" 2>/dev/null || true)
if [ -n "$PREV" ]; then
  git -C "$ROOT" diff --stat "$PREV" "$REF" > "$OUT/变更清单.txt"
  cat "$OUT/变更清单.txt"
else
  echo "（首个 tag，无对比基线）" > "$OUT/变更清单.txt"
fi

echo
echo "完成: $OUT/tree/superfw.fw"
