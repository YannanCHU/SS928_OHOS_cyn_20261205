# 香橙派sensor调试指南
- 本文档是基于迅龙香橙派开发板适配sensor驱动的调试指南。
## 1、Sensor驱动开发
- sensor购买后商家只提供了一个sensor文档资料，里面介绍了一些sensor的性能参数，但是缺少最关键的sensor初始化序列，可以去参考树莓派或瑞芯微的驱动代码里的对应sensor初始化序列。
- 照着sample案例里面的hy_s0603案例编写IMX219、OV5647的驱动。
- 照着sample案例里面的pqtool案例编写IMX219、OV5647的pqtool。
- 进入orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/mpp/sample目录，修改Makefile.param和smp_linux.mak文件为静态编译链；进入orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/mpp/sample/pqtool目录，修改Makefile文件为完全静态链接。
![8.png](./figures/8.png)
![9.png](./figures/9.png)
![10.png](./figures/10.png)
- 进入驱动代码（imx219、ov5647）里面执行编译命令`make clean`和`make`，在驱动代码（imx219、ov5647）里会生成一个lib/目录，里面有一个.a和.so文件。
![11.png](./figures/11.png)
- 进入pqtool里面，先创建一个libs/目录，然后将上一步驱动代码里生成的.so文件拷贝进去，在libs/目录下创建一个extdrv/空目录，然后回到上一级目录执行`make clean``make`。
![12.png](./figures/12.png)
## 2、开发板打开I2C设备
- 1.1 在香橙派上调试sensor所用的MIPI口是CAM0，这是个15 PIN的FFCMIPI口，信号是MIPI_RX0和MIPI_RX2的2lane，I2C设备号是I2C3，还需要打开GPIO15_1和GPIO15_2口。
- 打开orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/interdrv/sysconfig/pin_mux.c，在这里修改I2C和GPIO口。
![1.png](./figures/1.png)
![2.png](./figures/2.png)
- 打开orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/interdrv/sysconfig/sys_cfg.c，在文件里添加sensor的频率信息。
![5.png](./figures/5.png)
![6.png](./figures/6.png)
![7.png](./figures/7.png)
- 在重新编译之前我们还需要修改一处地方，打开orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/mpp/Makefile.linux.param，在文件里添加kernel的路径。
![3.png](./figures/3.png)
- 回到orangepi-build-aifly/external/cache/sources/hi3403-tools/smp/a55_linux/interdrv/sysconfig目录下执行下面指令重新编译生成sys_config.ko。
```
make clean
make
```
## 3、板端环境配置
- 将迅龙提供的镜像烧录到开发板上，启动开发板，账号和密码都是：orangepi。
- 打开/usr/lib/orangepi/orangepi-hardware-optimization，将376-382行注销，目的是为了不让系统自动加载load_hi3403文件，同时关闭桌面进程。
![4.png](./figures/4.png)
- 打开/etc/network/interfaces文件，将下面信息添加到文件末尾，这是为了给系统一个固定的ip地址，否则每次重启ip地址都会变化。
```
# 打开文件
vim /etc/network/interfaces

# 将下面内容写到文件末尾
auto eth0
iface eth0 inet static
    address 192.168.137.152
    netmask 255.255.255.0
    gateway 192.168.137.1
    hwaddress ether 00:d1:f3:09:bd:0c
    dns-nameservers 114.114.114.114 8.8.8.8
```
- 由于迅龙的镜像是Ubuntu22.04系统的，该系统的glib是2.35版本的，而我们的sample需要在glibc-2.38版本上才能运行，所以我们需要给系统安装一个隔离的glibc-2.38版本，执行下面的指令一步步安装就行，过程需要花点时间。
```
cd ~
wget https://ftp.gnu.org/gnu/glibc/glibc-2.38.tar.gz
tar xvf glibc-2.38.tar.gz
cd glibc-2.38
mkdir build
cd build
apt update
apt install gawk
../configure --prefix=/root/glibc-2.38/install --disable-sanity-checks
make -j$(nproc)
```
- 上面步骤做完后重启板端系统。
## 4、pqtool上板调试
- 将之前的pqtool程序整个拷贝到板端上，然后将板端路径/usr/lib/下的libss_ae.so和libss_awb.so这两个文件拷贝到pqtool/libs目录下，然后将/usr/lib/下原本的文件删除，紧接着将之前生成的系统配置文件sys_config.ko也拷贝到板端上，接下来的命令就是运行pqtool过程中的指令，每次系统重启都需要执行一遍。
- 重新加载ko，因为之前我们把系统上电自动加载ko和桌面给屏蔽掉了
```
cd /usr/lib/modules/6.6.86-hi3403/hi3403_mpp_ko

insmod /root/sys_config.ko sensors=sns0=ov5647,sns1=ov5647,sns2=ov5647,sns3=ov5647
insmod ot_osal.ko anony=1 mmz_allocator=ot mmz=anonymous,0,0xD0000000,768M
insmod ot_irq.ko
insmod ot_user_proc.ko
insmod ot_base.ko
insmod ot_sys.ko
insmod ot_tde.ko
insmod ot_vo.ko
insmod svp_npu/ot_svp_npu.ko
insmod gfbg.ko video="gfbg:vram0_size:32400,vram1_size:16200,vram3_size:4052"
insmod ot_hdmi.ko
insmod ot_mipi_tx.ko g_smooth=0
insmod ot_mipi_rx.ko
```
- 打开GPIO15_1和GPIO15_2接口，然后尝试和sensor通讯，如果通讯成功，有数字打印代表通讯成功，没有打印可能是sensor通讯地址错误。
```
echo 121 > /sys/class/gpio/export 2>/dev/null
echo out > /sys/class/gpio/gpio121/direction
echo 1 > /sys/class/gpio/gpio121/value

echo 122 > /sys/class/gpio/export 2>/dev/null
echo out > /sys/class/gpio/gpio122/direction
echo 1 > /sys/class/gpio/gpio122/value

#验证传感器 I2C 通信
i2cdetect -r -y 3
```
![13.png](./figures/13.png)
- 运行pqtool之前先打开pqtool/configs/ov5647/ov5647.ini（注意：调试哪个sensor进入那个sensor）文件
![15.png](./figures/15.png)
![16.png](./figures/16.png)
- 然后就可以开始运行pqtool程序了，进入pqtool，然后执行下面的指令，出现下面的输出就代表pqtool成功运行了。
```
# 注意这里的引用路径，如果你的路径不同需要修改

cd /root/pqtool && /root/glibc-2.38/build/elf/ld-linux-aarch64.so.1 \
  --library-path /usr/lib/:/usr/lib/svp_npu:/root/pqtool/libs:/root/pqtool/libs/libss_ae.so:/root/pqtool/libs/libss_awb.so:/root/pqtool/libs/extdrv/:/root/glibc-2.38/build:/root/glibc-2.38/build/math:/root/glibc-2.38/build/resolv:/root/glibc-2.38/build/nss:/root/glibc-2.38/build/nptl:/root/glibc-2.38/build/rt:/root/glibc-2.38/build/dlfcn:/root/glibc-2.38/build/malloc:/root/glibc-2.38/build/mathvec:/usr/lib/aarch64-linux-gnu \
  /root/pqtool/test_pqt
```
![14.png](./figures/14.png)
## 5、PQStream调试
- 打开PQStream工具，输入板端ip地址点击OK就能打开视频流。
![17.png](./figures/17.png)
![18.png](./figures/18.png)
## 6、等曝光测试
- sensor出流后可能效果很差，需要进行一系列的参数调试，在调试之前我们需要先做一个等曝光测试，测试通过了才能进行接下来的调试。
- 打开PQTools工具，输入正确的板端IP地址。
![19.png](./figures/19.png)
- 按下图切换bayer_format，通过观察PQStream视频流选择一个较好的模式。
![23.png](./figures/23.png)
- 切换到下图1、2、3的模式。等曝光测试的原理是：下图4 位置有4个参数exp_time、a_gain、d_gain、isp_d_gain，调试这4个数据，可以发现PQStream上的视频流会有变化，将这4个数据调到PQStream上的视频流有较好的效果，然后分成下面4组（以下数据是假设的，不是真实的，顺序按exp_time、a_gain、d_gain、isp_d_gain排列）
1. 50000    1024    1024    1024 (固定一组数据)
2. 25000    2048    1024    1024 (将exp_time减半、a_gain翻倍)
3. 25000    1024    2048    1024 (将exp_time减半、d_gain翻倍)
4. 25000    1024    1024    2048 (将exp_time减半、isp_d_gain翻倍)
![20.png](./figures/20.png)
- 上面4组数据，每组测试完的时候切换到下面的页面记录ave_lum数据，如果4组数据的ave_lum相同（误差在2以内）代表等曝光测试通过；或者也可每次切换数据的时候观察PQStream里的视频流变化是否很明显，若无明显变化也代表测试通过。如果等曝光测试没通过需要再回去修改sensor驱动代码。
![21.png](./figures/21.png)
## 7、黑电平标定
- 通过等曝光测试后首先进行黑电平测试。将sensor光圈整个遮住，然后按下图点击“Capture”，将图片保存到自己想要的目录下。
![22.png](./figures/22.png)
- 按下图步骤选择刚刚拍摄的RAW图。
![24.png](./figures/24.png)
- 先点击1再点击2就能得到3的黑电平数据；
![25.png](./figures/25.png)
- 该测试得到的数据是8bit的，需要将其 x4 后填入驱动代码ov5647_cmos_ex.h里面。
![26.png](./figures/26.png)
- 重新编译生成.so文件，替换板端上原来的.so文件，再重新运行pqtool，然后可以在pqtools工具上看到黑电平模式切换成manual，黑电平数据是我们刚刚写进去的。至此，黑电平标定完成。
![27.png](./figures/27.png)
## 8、NR标定
- NR标定需要借助专业的标定工具：标定灯箱、标准24色卡。
- 将sensor至于灯箱内，镜头对准24色卡，确保色卡占镜头1/2以上，可以按下图步骤查看。
![28.png](./figures/28.png)
- NR标定需要采集多组亮帧、暗帧、黑帧。打开灯箱的D65色温灯，采集不同ISO下的亮帧、暗帧、黑帧，ISO取100、200、400、800、1600、……（取到sensor能达到的最大ISO即可），ISO设置方式如下图。1、2、3部分先切换，然后a_gain、d_gain、isp_d_gain设置为1024，exp_time设置为最大，这是为了让抓的RAW图尽量亮。
![29.png](./figures/29.png)
- 如果exp_time最大时RAW图还是比较暗，可以降低sensor的fps为1。
![30.png](./figures/30.png)
![31.png](./figures/31.png)
- 首先采集亮帧，打开之前的界面，框上24色卡上最亮的色区（一般是左下角的亮度最大），会弹出一个亮度框，采集NR标定所需的RAW图需要Avr达到亮度的80%（最大值4095）
![32.png](./figures/32.png)
![33.png](./figures/33.png)
- 在每一个ISO下抓取20帧RAW图片，放到一个目录下，RAW图名字按照filename\_bright\_isoxxx.raw的方式命名（filename表示原文件名，xxx为测得RAW的ISO值）
![34.png](./figures/34.png)
- ISO更改的方式如下，保持另外3个数值不动，只改a_gain，1024时ISO为100，2048时ISO为200，以此类推，ISO也可在这里查看
![35.png](./figures/35.png)
![36.png](./figures/36.png)
- 暗帧的采集可以在亮帧每次ISO采集完以后，将exp_time减小为原来的1/16，文件命名filename\_dark\_isoxxx.raw，拍摄注意点与亮帧图像采集相同。
![37.png](./figures/37.png)
- 黑帧的采集需要将镜头盖住，不要接触到光线，然后更改不同的ISO值就行，exp_time的大小无所谓，文件命名可参考filename\_black\_isoxxx.raw。
- 亮帧、暗帧、黑帧采集完后就进入标定阶段，首先把亮、暗、黑帧的图片分别导入，导入操作如下。
![38.png](./figures/38.png)
- 导入图片后分别选择1中的亮、暗、黑帧import将RAW图导入对应板块，然后在2中输入ISO最大值，在3中输入每个RAW图对应的ISO值，点击4进行标定，然后点击5将数据导出。
![39.png](./figures/39.png)
- 将导出的文件中的数据填入驱动代码里。
![40.png](./figures/40.png)
## 9、MLSC标定
- MLSC模块的标定序列采集对象要求必须是亮度分布平坦且均匀的光源，同时采集对象必须保持平滑无纹理。我们采集对象为灯箱灰内壁，由于灯箱光源分布在内壁上有一定可能性分布不均匀，故最好保持镜头对准光源中心处，并尽量保证镜头捕获区域光源分布平坦。
- 分别在D65和D50光源下采集1帧RAW图，尽量保证镜头捕获区域光源分布平坦，镜头中心亮度需保持为最大值（4095）的70%，然后抓取1帧RAW，具体操作如下。
![41.png](./figures/41.png)
- 将抓取的两张RAW图导入。
![42.png](./figures/42.png)
- 然后在1处输入D65和D50的正确色温，点击2导入RAW图，将3处改为2，点击4进行标定，点击5将数据导出。
![43.png](./figures/43.png)
- 将导出的数据填入驱动代码中。
![44.png](./figures/44.png)
- 然后打开LSC。
![45.png](./figures/45.png)
- 重新编译后将.so拷贝到板端重启pqtool程序可以在这里看到我们标定的LSC数据。
![46.png](./figures/46.png)
## 10、AWB标定
- AWB标定需要用到24色卡和多种不同色温的灯光。先将色卡固定在灯箱中央，确保灯光能够完整照射到，将sensor摆好固定，确保色卡在sensor拍摄图的中间并占图像的1/2以上。然后进入pqtools工具的“Exposure Attr”界面，将模式全部切换成Auto，然后修改“compensation”的值，让sensor拍摄图上色卡最亮区域（一般是左下角白色区域）的平均值在80%（最大为4095）左右，
![47.png](./figures/47.png)
![48.png](./figures/48.png)
- 调整好角度和曝光强度以后，每个色温下都抓取一张1帧的RAW图，将图片导入，选择“color check 24”，在1处输入正确的RAW图色温，点击2导入AWB图，在3处选择三个选项（最好间隔着选，即小、中、大色温各选一个），点击4进行AWB标定，5的数据就是AWB标定出来的参数。
![49.png](./figures/49.png)
![50.png](./figures/50.png)
- 将AWB标定出来的数据填入驱动代码中，然后重新编译，将.so文件替换到板端上重新运行pqtool程序，可以在pqtools工具上查看到刚刚填入的AWB参数。
![51.png](./figures/51.png)
![52.png](./figures/52.png)
## 11、CCM标定
- CCM的标定可以直接使用AWB标定所用的RAW图，无需重新抓取。
- 如下图所示，CCM的导入必须一个一个RAW图来且必须按色温从高到低导入，1为勾选单个RAW图，2是将RAW图导入CCM，3是CCM标定，4是有几个RAW图填多大的数，5是每一张RAW图标定后将数据导入右边的表格，6是将刚刚标定好的CCM数据全部选上，7是将CCM标定数据应用到板端。
![53.png](./figures/53.png)
- 切换到pqtools工具上的界面，将CCM标定数据填入驱动代码中，然后重新编译.so文件，替换板端文件，重新运行pqtool程序，就可以看到CCM标定数据已经完成。
![54.png](./figures/54.png)