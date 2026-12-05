# numpy移植

## 1、软硬件环境

开发板：
交叉编译工具链：openEuler aarch64 GCC（`aarch64-openeuler-linux-gnu-gcc`）

编译链路径：`/home/gmy/openeuler/openeuler_gcc_arm64le/bin`（根据实际修改）

移植的Python版本：Python-3.13.2

工作目录：`/home/gmy/pegasus/vendor/opensource`

注：此移植在python3移植后进行，详情参考python3移植

提前设置环境：

```bash
#配置网络
ifconfig eth0 192.168.137.0 netmask 255.255.255.0
route add default gw 192.168.137.1
#设置python环境
export PATH=/root/zsks/python3.13_install/bin:$PATH
export PYTHONPATH=/root/zsks/python3.13_install/lib/python3.13:$PYTHONPATH
export LD_LIBRARY_PATH=/root/zsks/python3.13_install/lib/python3.13/lib-dynload:$LD_LIBRARY_PATH
```

## 2、在设备端为python3安装pip

```mk1.sh
python3 -m ensurepip --default-pip
```

## 3、更新pip

3.1首先在python3 lib-dynload中放入交叉编译openssl生成的 libssl.so.1.1 和 libcrypto.so.1.1 文件

![image-20260429192441720](./pic/image-20260429192441720.png)

3.2让板端联网，在网络共享页面先把√都取消，然后选择与当前连接的网线网络（如以太网）共享WiFi，确认后再重新√上，再次确认，即可上网

![image-20260429192617211](./pic/image-20260429192617211.png)

![image-20260429192623348](./pic/image-20260429192623348.png)

![image-20260429192628880](./pic/image-20260429192628880.png)

3.3ping百度网站，看是否连上网络

```mk1.sh
ping www.baidu.com
```

![image-20260429192651197](./pic/image-20260429192651197.png)

```mk1.sh
python3 -m pip install --upgrade pip -i https://mirrors.aliyun.com/pypi/simple/
```

## 4、使用pip下载numpy

```mk1.sh
pip install numpy==2.2.5 -i https://pypi.tuna.tsinghua.edu.cn/simple/
```



简单测试：

~~~bash
python3
import numpy
~~~

![image-20260429193016042](./pic/image-20260429193016042.png)

## 5、板端测试

- 将下面的内容复制到numpy_test.py中

```python
import numpy as np
import time

def test_numpy_functionality():
    """测试 NumPy 的基本功能"""
    print("=" * 50)
    print("NumPy 功能测试")
    print("=" * 50)

    # 1. 创建数组
    arr1 = np.array([1, 2, 3, 4, 5])
    arr2 = np.arange(0, 10, 2)  # 类似 range，但生成数组
    arr3 = np.zeros((3, 3))     # 3x3 零矩阵
    arr4 = np.random.rand(2, 2) # 2x2 随机矩阵

    print("\n1. 数组创建:")
    print(f"arr1: {arr1}")
    print(f"arr2 (0到10步长2): {arr2}")
    print(f"arr3 (3x3零矩阵):\n{arr3}")
    print(f"arr4 (2x2随机矩阵):\n{arr4}")

    # 2. 数学运算
    print("\n2. 数学运算:")
    print(f"arr1 + 10: {arr1 + 10}")          # 广播机制
    print(f"arr1 * arr2 (前5项): {arr1 * arr2[:5]}")
    print(f"sin(arr2): {np.sin(arr2)}")       # 三角函数

    # 3. 矩阵乘法
    matrix_a = np.array([[1, 2], [3, 4]])
    matrix_b = np.array([[5, 6], [7, 8]])
    dot_product = np.dot(matrix_a, matrix_b)  # 矩阵乘法
    print("\n3. 矩阵乘法 (np.dot):")
    print(f"matrix_a:\n{matrix_a}")
    print(f"matrix_b:\n{matrix_b}")
    print(f"结果:\n{dot_product}")

    # 4. 性能对比：NumPy vs 纯Python
    print("\n4. 性能对比 (计算1百万个数的平方):")
    size = 1_000_000

    # 纯Python
    py_list = list(range(size))
    start = time.time()
    py_result = [x ** 2 for x in py_list]
    py_time = time.time() - start

    # NumPy
    np_arr = np.arange(size)
    start = time.time()
    np_result = np_arr ** 2
    np_time = time.time() - start

    print(f"纯Python耗时: {py_time:.5f} 秒")
    print(f"NumPy耗时:    {np_time:.5f} 秒")
    print(f"NumPy比Python快 {py_time / np_time:.1f} 倍!")

    # 5. 高级功能：条件筛选
    print("\n5. 条件筛选 (找出arr2中大于5的数):")
    filtered = arr2[arr2 > 5]
    print(f"原始数组: {arr2}")
    print(f"筛选结果: {filtered}")

if __name__ == "__main__":
    test_numpy_functionality()
```

- 然后执行下面的命令，运行numpy测试代码

```sh
python3 numpy_test.py
```

‍![image-20260429193204312](./pic/image-20260429193204312.png)
