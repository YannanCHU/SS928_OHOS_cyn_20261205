# opencv-python移植

## 1、软硬件环境

开发板：

python版本：Python-3.13.2

移植的numpy版本：numpy-v2.2.5

opencv版本：opencv-v4.12.0.88

注：此移植在python3移植和numpy移植后进行，详情参考python3移植和numpy移植

提前设置环境：

```mk1.sh
#配置网络
ifconfig eth0 hw ether 00:d1:f3:09:bd:0c
ifconfig eth0 192.168.137.0 netmask 255.255.255.0
#设置python环境
export PATH=/root/zsks/python3.13_install/bin:$PATH
export PYTHONPATH=/root/zsks/python3.13_install/lib/python3.13:$PYTHONPATH
export LD_LIBRARY_PATH=/root/zsks/python3.13_install/lib/python3.13/lib-dynload:$LD_LIBRARY_PATH
```

## 2、使用pip下载opencv-python-headless

下载opencv-python无GUI版本

```mk1.sh
pip install opencv-python-headless -i https://pypi.tuna.tsinghua.edu.cn/simple/
```

## 3、板端测试

3.1测试opencv-python基本功能，将下面的内容复制到opencv_test.py中

```mk1.sh
import cv2
import numpy as np
import os

def test_opencv_without_ui():
    """无UI的OpenCV功能测试（通过文件保存和日志输出验证）"""
    print("=" * 50)
    print("OpenCV 无UI测试")
    print("=" * 50)

    # 创建临时测试目录
    os.makedirs("opencv_test_output", exist_ok=True)
    print("[日志] 创建输出目录: opencv_test_output")

    # 1. 生成测试图像
    test_image = np.zeros((200, 200, 3), dtype=np.uint8)
    cv2.rectangle(test_image, (50, 50), (150, 150), (0, 255, 0), 2)
    cv2.putText(test_image, "OpenCV Test", (30, 30), 
                cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
    cv2.imwrite("opencv_test_output/test_image.png", test_image)
    print("[日志] 生成测试图像: test_image.png")

    # 2. 图像处理（灰度化+边缘检测）
    gray_image = cv2.cvtColor(test_image, cv2.COLOR_BGR2GRAY)
    edges = cv2.Canny(gray_image, 100, 200)
    cv2.imwrite("opencv_test_output/edges.png", edges)
    print("[日志] 生成边缘检测结果: edges.png")

    # 3. 矩阵运算测试（修复：转换为float32）
    mat_a = np.random.rand(3, 3).astype(np.float32)  # 改为浮点矩阵
    mat_b = np.random.rand(3, 3).astype(np.float32)
    mat_mult = cv2.gemm(mat_a, mat_b, 1, None, 0)
    print("[矩阵运算] A * B = \n", mat_mult)

    # 4. 摄像头测试（无UI模式）
    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("[警告] 未检测到摄像头，跳过摄像头测试")
    else:
        ret, frame = cap.read()
        if ret:
            cv2.imwrite("opencv_test_output/camera_capture.png", frame)
            print("[日志] 摄像头捕获成功: camera_capture.png")
        cap.release()

    # 5. 特征检测（ORB）
    orb = cv2.ORB_create()
    kp = orb.detect(gray_image, None)
    kp_image = cv2.drawKeypoints(gray_image, kp, None, color=(0, 255, 0))
    cv2.imwrite("opencv_test_output/keypoints.png", kp_image)
    print("[日志] 生成特征点检测结果: keypoints.png")
    print(f"[特征检测] 共检测到 {len(kp)} 个特征点")

    # 6. 性能测试
    start_time = cv2.getTickCount()
    for _ in range(100):
        _ = cv2.blur(test_image, (5, 5))
    end_time = cv2.getTickCount()
    print(f"[性能] 100次模糊运算耗时: {(end_time - start_time)/cv2.getTickFrequency():.4f}秒")

    print("\n测试完成！结果已保存至 opencv_test_output 目录")

if __name__ == "__main__":
    test_opencv_without_ui()
```

然后执行下面的命令，运行opencv测试代码

```mk1.sh
python3 opencv_test.py
```

![image-20260429194406421](./pic/image-20260429194406421.png)

![image-20260429194459690](./pic/image-20260429194459690.png)

3.2测试opencv-python调用usb摄像头，将下面的内容复制到opencv_usb_test.py中

```mk1.sh
#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import cv2
import time

def main(device_index=0, num_frames=100, backend=cv2.CAP_V4L2):
    """
    在无 UI 情况下从 USB 摄像头读取 num_frames 帧并打印每帧的尺寸。

    :param device_index: 摄像头索引，0 表示第一个设备
    :param num_frames: 要读取的帧数
    :param backend: OpenCV 后端，可选 CAP_V4L2、CAP_ANY 等
    """
    # 打开摄像头
    cap = cv2.VideoCapture(device_index, backend)
    if not cap.isOpened():
        print(f"无法打开摄像头 (index={device_index})")
        return
    
    print("开始读取帧…按 Ctrl+C 可中断")

    try:
        for i in range(num_frames):
            ret, frame = cap.read()
            if not ret:
                print(f"第 {i} 帧读取失败，退出")
                break

            # 示例处理：打印帧的分辨率
            h, w = frame.shape[:2]
            print(f"帧 {i+1}/{num_frames} 大小：{w}x{h}")

            # 模拟处理时间
            time.sleep(0.01)

    except KeyboardInterrupt:
        print("用户中断")
    finally:
        cap.release()
        print("摄像头已释放，程序结束")

if __name__ == "__main__":
    # 可以通过修改以下参数来指定设备号或读取帧数
    main(device_index=0, num_frames=200)

```

然后执行下面的命令，运行opencv usb测试代码

```mk1.sh
python3 opencv_usb_test.py
```

![image-20260429194609500](./pic/image-20260429194609500.png)

3.3测试opencv-python中dnn模块

![image-20260429194639010](./pic/image-20260429194639010.png)

测试代码：代码中FaceDetectorYN 依赖底层的dnn模块，封装后无需前处理，效果更好,dnn_test.py

```mk1.sh
import cv2

# 1. 读取图片
image_path = "image.jpg"  # 替换为你的图片路径
img = cv2.imread(image_path)
if img is None:
    print("无法加载图片")
    exit(1)
orig_h, orig_w = img.shape[:2]

# 2. 初始化 FaceDetectorYN，使用原图大小并调松参数
detector = cv2.FaceDetectorYN.create(
    model="face_detection_yunet_2023mar.onnx",
    config="",
    input_size=(orig_w, orig_h),  # 与原图一致
    score_threshold=0.4,          # 提高置信度阈值到 0.4
    nms_threshold=0.5,            # NMS 阈值
    top_k=200                     # 保留最多 200 个候选
)

# 3. 检测人脸
_, faces = detector.detect(img)

# 4. 后处理：剔除过小的框
min_size = 50  # 小于 50 像素的宽高都视为噪声
filtered = []
if faces is not None:
    for face in faces:
        x, y, w, h, score = face[:5].astype(int)
        # 保留宽高都不小于阈值的框
        if w >= min_size and h >= min_size:
            filtered.append((x, y, w, h, score))

# 5. 在图像上绘制过滤后的人脸框
for x, y, w, h, score in filtered:
    cv2.rectangle(img, (x, y), (x + w, y + h), (0, 255, 0), 2)
    cv2.putText(
        img,
        f"{score/100:.2f}",
        (x, y - 5),
        cv2.FONT_HERSHEY_SIMPLEX,
        0.5,
        (0, 255, 0),
        1
    )

# 6. 保存结果并输出检测到的人脸数量
output_path = "output_image.jpg"
cv2.imwrite(output_path, img)
print(f"检测完成，检测到 {len(filtered)} 张人脸，结果已保存到 {output_path}")
```

运行以下命令进行测试：

```mk1.sh
python3 dnn_test.py
```

![image-20260429194651455](./pic/image-20260429194651455.png)

检测结果：

![image-20260429194703200](./pic/image-20260429194703200.png)



‍
