#pragma once
#include <Windows.h>
#include <iostream>
#include <assert.h>
#include <vector>
#include <dbghelp.h>
#pragma comment(lib, "Dbghelp.lib")
#define r_cast reinterpret_cast
#define s_cast static_cast

// 确保uint8_t等类型可用
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
