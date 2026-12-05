# 1.根据所在目录名称自动生成子工程的名称
get_filename_component(sub_project_name "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
# 2.对子工程进行命名
project(${sub_project_name})
# 3.添加调试标志
set(CMAKE_BUILD_TYPE Debug)
# 4.向子工程增加编译需要生成的执行体(为了区别各个演示程序，执行体使用子工程名来标识)
add_executable(${sub_project_name} 
    main_for_cxx.cpp
)
# 5.输出的可执行文件采用统一的名称elf
set_target_properties(${sub_project_name} PROPERTIES OUTPUT_NAME "elf")
# 6.安装执行体到子工程标识的子目录
install(TARGETS ${sub_project_name} RUNTIME DESTINATION ${sub_project_name} )
 