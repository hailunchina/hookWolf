cmake_minimum_required(VERSION 3.16)

# 项目信息
project(HookWolf 
    VERSION 1.0.0
    DESCRIPTION "Hook Detection Tool with GUI"
    LANGUAGES CXX
)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 编译选项
if(MSVC)
    # Visual Studio 编译选项
    add_compile_options(/W3 /WX- /MP)
    add_compile_definitions(_UNICODE UNICODE WIN32_LEAN_AND_MEAN)
    
    # Release 配置优化
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /Ob2 /DNDEBUG")
    
    # Debug 配置
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /Od /Zi /RTC1")
    
    # 设置运行时库
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    # GCC/Clang 编译选项
    add_compile_options(-Wall -Wextra -Wpedantic)
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
endif()

# Windows系统库（直接链接，不需要find_library）
if(WIN32)
    set(SYSTEM_LIBS
        dbghelp
        psapi
        comctl32
        shell32
        gdi32
        user32
        kernel32
        ole32
        oleaut32
        uuid
        comdlg32
        advapi32
        ntdll
    )
endif()

# 包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# 源文件分组
set(CORE_SOURCES
    base_modules/module.cpp
    base_modules/modules.cpp
    base_modules/rt_module.cpp
    tools/tools.cpp
    tools/utils.cpp
)

set(CORE_HEADERS
    shared.h
    base_modules/base_modules.h
    base_modules/rt_module.h
    tools/ntos.h
    tools/tools.h
    tools/utils.h
)

set(GUI_SOURCES
    gui/main.cpp
    gui/main_window.cpp
    gui/hook_scanner.cpp
    gui/disasm_view.cpp
)

set(GUI_HEADERS
    gui/main_window.h
    gui/hook_scanner.h
    gui/resource.h
)

# 资源文件
set(RESOURCE_FILES
    gui/resource.rc
)

# 创建核心静态库
add_library(HookWolfCore STATIC ${CORE_SOURCES} ${CORE_HEADERS})

# 核心库的编译定义
target_compile_definitions(HookWolfCore PRIVATE
    _CONSOLE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
)

# 核心库链接的系统库
if(WIN32)
    target_link_libraries(HookWolfCore
        dbghelp
        ntdll
        kernel32
        user32
    )
endif()

# 命令行版本可执行文件
add_executable(hookWolf hookWolf.cpp)
target_link_libraries(hookWolf HookWolfCore)
target_compile_definitions(hookWolf PRIVATE _CONSOLE)

# GUI版本可执行文件
add_executable(hookWolfGUI WIN32 ${GUI_SOURCES} ${GUI_HEADERS} ${RESOURCE_FILES})

# GUI版本的编译定义
target_compile_definitions(hookWolfGUI PRIVATE
    _WINDOWS
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
)

# GUI版本链接库
if(WIN32)
    target_link_libraries(hookWolfGUI
        HookWolfCore
        ${SYSTEM_LIBS}
    )
endif()

# 设置GUI版本需要管理员权限
if(MSVC)
    set_target_properties(hookWolfGUI PROPERTIES
        LINK_FLAGS "/MANIFESTUAC:\"level='requireAdministrator' uiAccess='false'\""
    )
endif()

# 安装配置
# install(TARGETS hookWolf hookWolfGUI HookWolfCore
#     RUNTIME DESTINATION bin
#     LIBRARY DESTINATION lib
#     ARCHIVE DESTINATION lib
# )

# 安装文档
# install(FILES 
#     README.md 
#     README_GUI.md 
#     LICENSE
#     DESTINATION doc
# )

# # CPack 配置（用于创建安装包）
# set(CPACK_PACKAGE_NAME "HookWolf")
# set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
# set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
# set(CPACK_PACKAGE_VENDOR "HookWolf Team")
# set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

# if(WIN32)
#     set(CPACK_GENERATOR "NSIS;ZIP")
#     set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
#     set(CPACK_NSIS_MODIFY_PATH ON)
# endif()

# include(CPack)
