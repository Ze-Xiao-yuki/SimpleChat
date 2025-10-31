// SimpleClient.cpp
#include "pch.h"
#include "SimpleClient.h"
#include "IPDlg.h"
#include "LoginDlg.h"
#include "MainDlg.h"
#include "afxdialogex.h"
#include <afxdisp.h>
#include <afxshellmanager.h>

//#define ENABLE_AUTO_LOGIN

// 全局应用对象定义
CSimpleClientApp theApp;

BEGIN_MESSAGE_MAP(CSimpleClientApp, CWinApp)
    ON_COMMAND(ID_APP_ABOUT, &CSimpleClientApp::OnAppAbout)
END_MESSAGE_MAP()

CSimpleClientApp::CSimpleClientApp() noexcept {
    // 支持重启管理器
    m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;

    // TODO: 在此处添加构造代码
}

BOOL CSimpleClientApp::InitInstance()
{
    // 经典控件初始化（必须最先调用）
    ::InitCommonControls();

    // 基础MFC初始化
    CWinApp::InitInstance();
    AfxEnableControlContainer();

#ifdef ENABLE_AUTO_LOGIN
    // ? 自动化测试流程
    if (m_client.Connect("127.0.0.1", 8889))
    {
        if (m_client.Login("aaaa", "333333"))  // 使用您的测试账号
        {
            CMainDlg mainDlg;
            m_pMainWnd = &mainDlg;
            mainDlg.DoModal();
            return TRUE;
        }
        else
        {
            AfxMessageBox(_T("自动登录失败，请手动登录"));
            // 显示IP输入窗口
            CIPDlg ipDlg;
            m_pMainWnd = &ipDlg;
            if (ipDlg.DoModal() != IDOK)
                return FALSE;

            // 显示登录窗口（修复原bug的关键）
            CLoginDlg loginDlg;
            m_pMainWnd = &loginDlg;
            if (loginDlg.DoModal() != IDOK)
                return FALSE;

            // 显示主界面
            CMainDlg mainDlg;
            m_pMainWnd = &mainDlg;
            mainDlg.DoModal();

            return TRUE;  // 保持应用运行

        }
    }
#endif
        //CIPDlg ipDlg;
        //m_pMainWnd = &ipDlg;
        //if (ipDlg.DoModal() != IDOK)
        //    return FALSE;

        //// 显示登录窗口（修复原bug的关键）
        //CLoginDlg loginDlg;
        //m_pMainWnd = &loginDlg;
        //if (loginDlg.DoModal() != IDOK)
        //    return FALSE;

        //// 显示主界面
        //CMainDlg mainDlg;
        //m_pMainWnd = &mainDlg;
        //mainDlg.DoModal();

        //return TRUE;
   

    //// 注意：需要在ExitInstance中删除
    //return TRUE;
    CIPDlg ipDlg;
    if (ipDlg.DoModal() != IDOK)
        return FALSE;  // 用户取消IP输入

    CLoginDlg loginDlg;
    if (loginDlg.DoModal() != IDOK)
        return FALSE;  // 登录失败

    // 3. 只有登录成功才创建主窗口
   auto* pMainDlg = new CMainDlg();
    m_pMainWnd = pMainDlg;
    pMainDlg->DoModal(); // 模态运行

    return TRUE;
}

int CSimpleClientApp::ExitInstance() {
    // 清理资源
  /*  m_client.Disconnect();*/
    delete m_pMainWnd; // 释放主窗口
    return CWinApp::ExitInstance();
}

void CSimpleClientApp::OnAppAbout() {
    // 简单的关于对话框
    CDialogEx aboutDlg(IDD_ABOUTBOX);
    aboutDlg.DoModal();
}

void CSimpleClientApp::InitializeApp() {
    // 应用程序初始化
    SetRegistryKey(_T("SimpleChatClient"));

    // 初始化全局设置
    LoadStdProfileSettings(4);  // 加载标准INI文件选项

    // 设置应用程序文档模板（非文档/视图应用可忽略）

    // 启用DDE执行
    EnableShellOpen();
    RegisterShellFileTypes(TRUE);

    // 初始化网络客户端
    if (!m_client.InitializeWinSock()) {
        AfxMessageBox(_T("网络初始化失败"));
    }
}