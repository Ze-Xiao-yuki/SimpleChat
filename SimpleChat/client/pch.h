// pch.h
#ifndef PCH_H
#define PCH_H

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='5.82.0.0' processorArchitecture='*'\"")

// MFC核心头文件
#include <afxwin.h>         // 核心MFC组件
#include <afxext.h>         // MFC扩展（如工具栏）
#include <afxcmn.h>         // 公共控件（如CListCtrl）
#include <afxstr.h>         // CString支持

// Windows SDK
#include <winsock2.h>       // 网络通信
#include <ws2tcpip.h>       // IP地址处理
#pragma comment(lib, "ws2_32.lib") // 链接库

// 标准库
#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <stdexcept>

// 项目头文件
#include "Resource.h"
#include "ProtocolDefs.h"
#include "ProtocolHelper.h"
#include "ChatClient.h"
#include "SimpleClient.h"

// 字符编码转换
#include <atlbase.h>
#include <atlconv.h>        // 用于CT2A/CA2T转换

#endif // PCH_H