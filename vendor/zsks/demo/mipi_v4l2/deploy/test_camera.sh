#!/bin/bash
# test_camera.sh —— MIPI-V4L2 相机链路测试脚本（板端运行，OpenCV 链路）
#
# 链路： sensor -> MIPI RX -> VI(ISP) -> VI 扩展通道(1920x1080 YVU)
#        写侧换序 NV12 -> /dev/video3(v4l2loopback) -> OpenCV 读回/处理 -> VO -> HDMI
#
# 用法：
#   ./test_camera.sh --opencv                      # OpenCV 链路（300 帧，左上角状态文字）
#   ./test_camera.sh --opencv --live               # 一直跑（Ctrl-C 停止后自动还原）
#   ./test_camera.sh --all                         # 自检（快速 10 帧 -> 完整 300 帧 + 抓屏）
#
# 通用选项：
#   --frames N     帧数（默认 300）
#   --dump FILE    退出前抓屏到 FILE（NV12 raw，并自动转同名 .png）
#   --no-restore   测完不还原（默认测完恢复 vi2vo_cv -n 0 常驻显示）
#   --quiet        安静模式（少打周期计时）
#   -h, --help     本帮助
#
# 说明：
#   * 启动前自动 insmod v4l2loopback，并清理旧实例（等旧进程完整退出后才起新实例，
#     避免抢 VI/MPP 资源 —— 历史踩坑；强杀会留 MPP 脏状态，必要时重试一次或重启板子）。
#   * 有限帧测试统一套 timeout 兜底，不会卡死。
#   * 日志 /tmp/tc_*.log；抓屏 --dump 指定（NV12 raw，自动转同名 .png）。
set -u

BIN_DIR=${BIN_DIR:-/root/mipi-v4l2/bin}
KO=${KO:-/root/mipi-v4l2/ko/v4l2loopback.ko}
DEV=${DEV:-/dev/video3}
LIVE_LOG=${LIVE_LOG:-/root/vi2vo_cv_live.log}

MODE=""
FRAMES=300
DUMP=""
LIVE=0
RESTORE=1
QUIET=0
RC=0

trap '' INT   # 脚本自身不退出；--live 时让子进程处理 Ctrl-C，之后仍能还原

usage() {
    cat << 'EOF'
用法：
  ./test_camera.sh --opencv                      # OpenCV 链路（300 帧，左上角状态文字）
  ./test_camera.sh --opencv --live               # 一直跑（Ctrl-C 停止后自动还原）
  ./test_camera.sh --all                         # 自检（快速 10 帧 -> 完整 300 帧 + 抓屏）

通用选项：
  --frames N     帧数（默认 300）
  --dump FILE    退出前抓屏到 FILE（NV12 raw，并自动转同名 .png）
  --no-restore   测完不还原（默认测完恢复 vi2vo_cv -n 0 常驻显示）
  --quiet        安静模式（少打周期计时）
  -h, --help     本帮助
EOF
    exit 0
}

while [ $# -gt 0 ]; do
    case "$1" in
        --opencv) MODE=opencv ;;
        --all)    MODE=all ;;
        --frames) shift; FRAMES="${1:-300}" ;;
        --dump)   shift; DUMP="${1:-}" ;;
        --live)   LIVE=1 ;;
        --no-restore) RESTORE=0 ;;
        --quiet|-q) QUIET=1 ;;
        -h|--help) usage ;;
        *) echo "未知参数: $1（-h 看用法）"; exit 2 ;;
    esac
    shift
done
[ -z "$MODE" ] && { echo "用法: $0 --opencv|--all [选项]（-h 看全部）"; exit 2; }

step() { echo; echo "=== $* ==="; }

need_env() {
    step "环境准备"
    if ! lsmod | grep -q v4l2loopback; then
        echo "insmod v4l2loopback ..."
        insmod "$KO" devices=1 video_nr=3 || { echo "!! insmod 失败"; exit 1; }
        sleep 1
    else
        echo "(v4l2loopback 已加载)"
    fi
    [ -e "$DEV" ] || { echo "!! 节点 $DEV 不存在"; exit 1; }
    echo "节点: $(cat /sys/devices/virtual/video4linux/video3/format 2>/dev/null)"
}

stop_all() {
    step "清理运行中的实例"
    pkill -x vi2vo_cv 2>/dev/null
    local i=0
    while pgrep -x vi2vo_cv >/dev/null 2>&1; do
        i=$((i+1))
        if [ $i -gt 40 ]; then
            echo "(SIGTERM 未退出，强杀)"
            pkill -9 -x vi2vo_cv 2>/dev/null
            break
        fi
        sleep 0.5
    done
    sleep 2   # 等 MPP/VO 资源释放，避免新实例抢占导致启动失败
    echo "(已清空)"
}

# 运行 $1 程序，其余为其参数；有限帧自动加 timeout 兜底
run_prog() {
    local prog="$1"; shift
    local -a args=("$@")
    local tmo=$(( FRAMES / 10 + 90 ))
    step "运行 $prog ${args[*]}"
    if [ "$LIVE" = 1 ]; then
        "$BIN_DIR/$prog" "${args[@]}"
    else
        timeout "$tmo" "$BIN_DIR/$prog" "${args[@]}"
    fi
    RC=$?
    [ $RC -eq 124 ] && echo "!! 超时（${tmo}s）被杀"
    echo "退出码: $RC"
    return $RC
}

dump_png() {
    [ -z "$1" ] && return 0
    [ -e "$1" ] || return 0
    step "抓屏转 PNG: $1"
    python3 - "$1" << 'PYEOF' || echo "(PNG 转换失败/跳过)"
import sys, numpy as np, cv2
p = sys.argv[1]
d = open(p, 'rb').read()
img = np.frombuffer(d, np.uint8).reshape(1080 * 3 // 2, 1920)
bgr = cv2.cvtColor(img, cv2.COLOR_YUV2BGR_NV12)
out = p.rsplit('.', 1)[0] + '.png'
cv2.imwrite(out, bgr)
print('PNG:', out, bgr.shape)
PYEOF
}

restore_live() {
    if [ "$RESTORE" != 1 ]; then
        echo "(--no-restore：不还原)"
        return 0
    fi
    step "还原常驻（vi2vo_cv -n 0）"
    nohup "$BIN_DIR/vi2vo_cv" -n 0 > "$LIVE_LOG" 2>&1 &
    sleep 6
    pgrep -a vi2vo_cv | head -2
    cat /sys/devices/virtual/video4linux/video3/format 2>/dev/null
}

# 组装参数
OPENCV_ARGS=(-n "$FRAMES")
[ "$QUIET" = 1 ] && OPENCV_ARGS+=(-q)
[ -n "$DUMP" ] && OPENCV_ARGS+=(-s "$DUMP")

case "$MODE" in
opencv)
    need_env; stop_all
    run_prog vi2vo_cv "${OPENCV_ARGS[@]}"
    dump_png "$DUMP"
    restore_live
    ;;
all)
    need_env; stop_all
    step "[0/2] 快速验证：vi2vo_cv -n 10"
    if timeout 90 "$BIN_DIR/vi2vo_cv" -n 10 > /tmp/tc_q.log 2>&1; then
        grep -aE '\[diag\]|结论' /tmp/tc_q.log | head -5
        echo "快速验证通过"
    else
        echo "!! 快速验证失败（日志 /tmp/tc_q.log）"
        tail -12 /tmp/tc_q.log
        restore_live
        exit 1
    fi
    stop_all
    step "[1/2] OpenCV 链路：vi2vo_cv -n 300"
    timeout 150 "$BIN_DIR/vi2vo_cv" -n 300 -s /tmp/tc_cv.raw > /tmp/tc_cv.log 2>&1
    echo "退出码: $?"
    grep -aE '读侧计时·总计|结论' /tmp/tc_cv.log | tail -2
    stop_all
    dump_png /tmp/tc_cv.raw
    restore_live
    ;;
esac

echo
echo "日志：/tmp/tc_*.log；抓屏：/tmp/tc_cv.raw/.png"
exit $RC