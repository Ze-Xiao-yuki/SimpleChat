// SimpleClient.h
#pragma once
#include "resource.h"
#include "ChatClient.h"


class CSimpleClientApp : public CWinApp {
public:
    ChatClient m_client; // 网络客户端实例

    CSimpleClientApp() noexcept;

    // 重写
    virtual BOOL InitInstance() override;
    virtual int ExitInstance() override;

    // 消息处理
    afx_msg void OnAppAbout();
    DECLARE_MESSAGE_MAP()

private:
    void InitializeApp();
};

// 全局应用对象声明
extern CSimpleClientApp theApp;