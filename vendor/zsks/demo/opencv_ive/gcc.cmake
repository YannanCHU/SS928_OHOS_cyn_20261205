# 这个文件是gcc专用的配置文件,不适合clang等其它编译器。

# 设置交叉编译器
set(CUST_CROSS_TOOL_CHAIN_PATH "/home/hispark/openeuler_gcc_arm64le/bin") 
set(CMAKE_C_COMPILER "${CUST_CROSS_TOOL_CHAIN_PATH}/aarch64-openeuler-linux-gnu-gcc")
set(CMAKE_CXX_COMPILER "${CUST_CROSS_TOOL_CHAIN_PATH}/aarch64-openeuler-linux-gnu-g++")
set(CUST_GDB_EXECUTABLE "${CUST_CROSS_TOOL_CHAIN_PATH}/aarch64-openeuler-linux-gnu-gdb")


