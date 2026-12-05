# 这个文件是clang专用的配置文件,不适合gcc等其它编译器。

# 设置交叉编译器
set(CUST_CROSS_TOOL_CHAIN_PATH "/home/hispark/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin") 
set(CMAKE_C_COMPILER "${CUST_CROSS_TOOL_CHAIN_PATH}/aarch64-unknown-linux-ohos-clang" CACHE PATH "build tools" FORCE)
set(CMAKE_CXX_COMPILER "${CUST_CROSS_TOOL_CHAIN_PATH}/aarch64-unknown-linux-ohos-clang++" CACHE PATH "build tools" FORCE)


