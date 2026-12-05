#! /bin/sh

# 设置超时时间（秒）
TIMEOUT=60

# 输出文件
OUTPUT_FILE="result.csv"

# 循环次数
LOOP_COUNT=0

# 手动列出所有demo目录（确保顺序正确）
demos=(
    "001_dilate_demo"
    "002_erode_demo"
    "003_sobel_demo"
    "004_bin_and_demo"
    "005_bin_or_demo"
    "006_bin_xor_demo"
    "007_bin_sub_demo"
    "008_resize_demo"
    "009_ncc_demo"
    "010_ccl_demo"
    "011_filter_demo"
    "012_order_stats_filter_demo"
    "013_threshold_demo"
    "014_dma"
    "015_threshold_s16_demo"
    "016_threshold_u16_demo"
    "017_16bit_to_8bit_demo"
    "018_integ_demo"
    "019_hist_demo"
    "020_map_demo"
    "021_mag_and_ang"
    "022_add_demo"
)

# 运行一轮测试
run_one_loop() {
    echo ""
    echo "======================================"
    echo "第 ${LOOP_COUNT} 轮测试开始"
    echo "======================================"
    echo ""
    
    # 清空本轮输出文件
    > "$OUTPUT_FILE"
    
    for demo in "${demos[@]}"; do
        if [ -d "$demo" ] && [ -x "$demo/elf" ]; then
            # 运行程序并捕获输出，过滤掉mmz相关信息
            output=$(timeout $TIMEOUT "$demo/elf" 2>&1 | grep -v "mmz_userdev")
            
            # 提取加速比信息
            speedup=$(echo "$output" | grep "加速比")
            
            if [ -n "$speedup" ]; then
                echo "  ✓ $speedup"
                echo "$speedup" >> "$OUTPUT_FILE"
            else
                echo "  ✗ 未找到加速比输出"
            fi
        else
            echo "跳过: $demo (目录不存在或无elf文件)"
        fi
        
        # 检查是否有用户输入 'q' 或 'Q'
        if read -t 0.1 -n 1 key 2>/dev/null; then
            if [ "$key" = "q" ] || [ "$key" = "Q" ]; then
                echo ""
                echo "======================================"
                echo "检测到退出命令，正在停止测试..."
                echo "======================================"
                return 1
            fi
        fi
    done
    
    echo ""
    echo "======================================"
    echo "第 ${LOOP_COUNT} 轮测试完成"
    echo "======================================"
    
    return 0
}

# 主程序
echo "======================================"
echo "OpenCV IVE 性能测试脚本 (循环模式)"
echo "超时时间: ${TIMEOUT}秒"
echo "输出文件: ${OUTPUT_FILE}"
echo "按 q 或 Q 退出测试"
echo "======================================"

# 无限循环运行
while true; do
    LOOP_COUNT=$((LOOP_COUNT + 1))
    
    # 运行一轮测试，如果返回非零则退出
    run_one_loop
    if [ $? -ne 0 ]; then
        echo "已停止测试，共运行 ${LOOP_COUNT} 轮"
        exit 0
    fi
    
    # 每轮结束后检查输入
    echo ""
    echo "--------------------------------------"
    echo "按任意键停止，否则继续下一轮..."
    echo "--------------------------------------"
    
    # 等待1秒，同时检测输入
    if read -t 1 -n 1 key 2>/dev/null; then
        if [ "$key" = "q" ] || [ "$key" = "Q" ]; then
            echo ""
            echo "======================================"
            echo "检测到退出命令，正在停止测试..."
            echo "======================================"
            echo "已停止测试，共运行 ${LOOP_COUNT} 轮"
            exit 0
        fi
    fi
done