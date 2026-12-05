## 1.项目介绍

* 本目录是由中山旷视微电子科技有限责任公司与海思深度合作的生态开源项目，旨在为广大开发者提供便利、高效、好用的第三方软件及工具。助力海思生态更上一个台阶。
* demo目录是我们基于SS928平台开发的实用案例，包括：基于OpenCV的人脸检测案例、基于HNR的夜间超微光案例、基于YoloV8的水果识别及语音播报案例、基于KCF的目标跟踪案例、基于YoloV8的强逆光下的人脸检测案例，同时我们还基于IVE实现了OpenCV的硬件加速，帮助熟悉OpenCV的开发者，以最小的学习成本，就能够很好的使用海思SS928平台的硬件加速模块。
* 我们基于SS928平台移植的常见第三方软件，包括：python、numpy、OpenCV、libv4l2、alsa-lib、ffmpeg、libacamera第三方软件，doc目录就是我们提供的相关移植文档和开发文档，旨在帮助开发者快速移植场见的第三方软件。同时我们还对海思SS928的MPP模块进行了python化的封装，让开发者只需要使用几行python代码，就能够很好的完成一个海思案例的开发。
* patch目录，是我们基于SS928的SDK包，提供的一些补丁代码，方便开发者更好的使用我们的参考案例。



## 2.开发板镜像构建指南

**如果您不需要构建开发板系统镜像，可自行访问下方链接下载对应系统镜像，并进行烧写即可。**



* 注意：如果您想在开发板上面运行海思mpp的各种案例，请选择**无桌面版本**。

| 操作系统              | 下载链接                                                     |
| --------------------- | ------------------------------------------------------------ |
| OpenHarmony桌面版本   | 链接: https://pan.baidu.com/s/1sWS8B6MFO1_bSn6tiRpZ-Q 提取码: 1jq8 |
| OpenHarmony无桌面版本 | 链接: https://pan.baidu.com/s/1I0SQjVPaYHfwwcmy9w0FhQ 提取码: mn7w |
| Ubuntu24.04桌面版本   | 链接: https://pan.baidu.com/s/1CbOAy5wjvcRiwE4WRMe3cQ 提取码: w584 |
| Ubuntu24.04无桌面版本 | 链接: https://pan.baidu.com/s/1csbikvIlU4uARZ81YrhmiQ 提取码: e9xe |



**如果您想体验开发板系统的整个构建过程，可自行访问下方链接，选择感兴趣的操作系统进行体验。**

| 操作系统    | 链接                                                         |
| ----------- | ------------------------------------------------------------ |
| OpenHarmony | [OpenHarmony系统镜像构建指南](./docs/clang/openharmony系统镜像构建/OpenHarmony系统镜像构建指南.md) |
| Ubuntu      | [Ubuntu系统镜像构建指南](./docs/gcc/ubuntu系统镜像构建/ubuntu系统镜像构建指南.md) |



## 3.参考案例

### [opencv_dnn](./demo/opencv_dnn/README.md)

* 本案例主要是基于OpenCV，将USB camera采集到的图片送到人脸检测模型进行推理，将得到的结果通过HDMI，显示在外接显示屏上面。

### [hnr_auto](./demo/hnr_auto/README.md)

* 本案例主要是基于海思的hnr案例，实现夜间超微光的功能，当外接ISO到达一定阈值是，自动切换到hnr模型，使得在黑暗条件下也能清楚看到画面。

### [fruit_identify](./demo/fruit_identify/README.md)

* 本案例是基于YoloV8实现的一个水果分类的案例，通过USB Camera，将采集到的图片送到水果检测模型中进行推理，当检测到特定水果时，会通过外接显示屏实时显示水果的种类以及执行度，并框住水果的具体位置，并通过耳机播放出此时识别到的水果类别。

### [sample_kcf_track](./demo/sample_kcf_track/README.md)

* 基于KCF+Track模型，通过USB Camera，将采集到的图片送到KFC+trak模型，实现对目标的实时跟踪效果。

### [face_detection](./demo/face_detection/README.md)

* 本案例主要使用pytorch框架，基于YoloV8，使用大量的特殊场景下的人脸数据，训练出来的强逆光下的人脸检测模型，通过USB Camera，将采集到的图片送到人脸检测模型中进行推理，当检测到人脸时，会在人脸区域画出矩形，并实时的通过外接HDMI线显示在外接显示屏上。

### [opencv_ive](./demo/opencv_ive/README.md)

* 本案例主要是中山旷视基于opencv开发的IVE算子加速API接口，方便开发者在调用opencv原生算子API的同时实现了IVE硬件加速的效果。



## 4.第三方软件

| 第三方软件 | 软件介绍                                                     | 开发文档                                                     |
| ---------- | ------------------------------------------------------------ | ------------------------------------------------------------ |
| python     | 文档主要包括python源码包下载、依赖软件安装、交叉编译及安装、板端测试等内容 | [clang版本](./docs/clang/python/README.md)<br />[gcc版本](./docs/gcc/python/README.md) |
| numpy      | 文档主要包括numpy源码包下载、交叉编译及安装、板端测试等内容。<br /> 注意：在板端使用numpy之前，必须把python移植好 | [clang版本](./docs/clang/numpy/README.md)<br />[gcc版本](./docs/gcc/numpy/README.md) |
| opencv     | 文档主要包括python源码包下载、交叉编译及安装、板端测试(包括python代码和CPP的测试)等内容。<br /> 注意：如果想使用python代码调用OpenCV接口，必须把python移植好。 | [clang版本](./docs/clang/opencv/README.md)<br />[gcc版本](./docs/gcc/opencv/README.md) |
| libv4l2    | 文档主要包括libv4l2源码包下载、依赖软件安装、交叉编译及安装、板端测试等内容。 | [clang版本](./docs/clang/libv4l2/README.md)<br />[gcc版本](./docs/gcc/libv4l2/README.md) |
| alsa-lib   | 文档主要包括alsa-lib源码包下载、依赖软件安装、交叉编译及安装、板端测试等内容。 | [clang版本](./docs/clang/alsa-lib/README.md)<br />[gcc版本](./docs/gcc/alsa-lib/README.md) |
| ffmpeg     | 文档主要包括ffmpeg源码包下载、依赖软件安装、交叉编译及安装、板端测试，以及ffmpeg硬件加速（调用SS928的硬件编解码模块）等内容。 | [clang版本](./docs/clang/ffmpeg/README.md)<br />[gcc版本](./docs/gcc/ffmpeg/README.md) |
| libcamera  | 文档主要包括libcamera源码包下载、依赖软件安装、交叉编译及安装、板端测试等内容。 | [clang版本](./docs/clang/libcamera/README.md)<br />[gcc版本](./docs/gcc/libcamera/README.md) |



