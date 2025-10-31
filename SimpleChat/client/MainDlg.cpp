// MainDlg.cpp
#include "pch.h"
#include "MainDlg.h"
#include "UpdateDlg.h"
#include "RequestsDlg.h"
#include "SimpleClient.h"

IMPLEMENT_DYNAMIC(CMainDlg, CDialogEx)

CMainDlg::CMainDlg(CWnd* pParent) : CDialogEx(IDD_MAIN, pParent) {}
CMainDlg::~CMainDlg() {}

void CMainDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_FRIEND_LIST, m_listFriends);
    DDX_Control(pDX, IDC_MESSAGES, m_listMessages);
    DDX_Control(pDX, IDC_EDIT, m_editMessage);
    DDX_Control(pDX, IDC_FRIEND_INFO, m_editFriendInfo);
    DDX_Control(pDX, IDC_MYUN, m_editMyUN);
}

BEGIN_MESSAGE_MAP(CMainDlg, CDialogEx)
    ON_BN_CLICKED(IDC_SEND, &CMainDlg::OnBnClickedSend)
    ON_BN_CLICKED(IDC_TO_UPDATE, &CMainDlg::OnBnClickedToUpdate)
    ON_BN_CLICKED(IDC_TO_REQUESTS, &CMainDlg::OnBnClickedToRequests)
    ON_LBN_SELCHANGE(IDC_FRIEND_LIST, &CMainDlg::OnLbnSelchangeFriendList)
    ON_EN_CHANGE(IDC_MYUN, &CMainDlg::OnEnChangeMyun)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CMainDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    // 设置控件样式
    CString strTitle;
    strTitle.Format(_T("%s"),
        CString(CA2CT(theApp.m_client.GetCurrentUsername().c_str(), CP_UTF8)));
    SetDlgItemText(IDC_MYUN, strTitle);

    CFont font;
    font.CreatePointFont(90, _T("微软雅黑"));
    m_listMessages.SetFont(&font);
    font.Detach();

    m_listMessages.InsertColumn(0, _T("时间"), LVCFMT_LEFT, 12000);
    m_listMessages.InsertColumn(1, _T("发送者"), LVCFMT_LEFT, 80);
    m_listMessages.InsertColumn(2, _T("内容"), LVCFMT_LEFT, 300);

    m_editFriendInfo.SetReadOnly(TRUE);
    m_editFriendInfo.SetFont(GetFont());

    m_editFriendInfo.ModifyStyle(ES_MULTILINE | WS_VSCROLL, 0);
    
    // 加载好友列表
    LoadFriends();
    
    
    m_listMessages.RedrawWindow();

    return TRUE;
}
BOOL CMainDlg::OnEraseBkgnd(CDC* pDC) {
    CRect rect;
    GetClientRect(&rect);

    // 高对比度橙黄→深橙渐变
    TRIVERTEX vert[2] = {
        // 顶部：更亮的橙黄色 (FFCC00)
        {0, 0, 255 << 8, 204 << 8, 0 << 8, 0},
        // 底部：更深的铁锈橙 (B34700)
        {rect.right, rect.bottom, 179 << 8, 71 << 8, 0 << 8, 0}
    };

    GRADIENT_RECT gRect = { 0, 1 };
    pDC->GradientFill(vert, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
    return TRUE;
}
void CMainDlg::LoadFriends() {
    m_listFriends.ResetContent();
    auto friends = theApp.m_client.GetFriends();

    for (size_t i = 0; i < friends.size(); i += 2) {
        if (i + 1 >= friends.size()) break;

        int friendId = std::stoi(friends[i]);
        CString entry;
        entry.Format(_T("%s (ID:%d)"), CStringW(friends[i + 1].c_str()), friendId);
        int index = m_listFriends.AddString(entry);
        m_listFriends.SetItemData(index, friendId);
    }
}

/*void CMainDlg::RefreshMessages() {
    m_listMessages.ResetContent();
    if (m_selectedFriendId == -1) return;

    auto messages = theApp.m_client.GetMessages(m_selectedFriendId);
    for (const auto& msg : messages) {
        CString formattedMsg;
        formattedMsg.Format(_T("[%s] %s: %s"),
            CStringW(msg[2].c_str(), CP_UTF8),  // 时间
            CStringW(msg[0].c_str(), CP_UTF8),  // 发送者
            CStringW(msg[1].c_str(), CP_UTF8)); // 内容
        m_listMessages.AddString(formattedMsg);
    }
    m_listMessages.SetTopIndex(m_listMessages.GetCount() - 1);
}*/

void CMainDlg::OnBnClickedSend() {
    if (m_selectedFriendId == -1) {
        AfxMessageBox(_T("请先选择好友"));
        return;
    }

    CString message;
    m_editMessage.GetWindowText(message);
    if (message.IsEmpty()) return;

    CT2A pszMessage(message, CP_UTF8);
    if (theApp.m_client.SendMessage(m_selectedFriendId, std::string(pszMessage))) {
        m_editMessage.SetWindowText(_T(""));
        LoadMessages(m_selectedFriendId);  // 直接调用LoadMessages刷新
    }
    else {
        AfxMessageBox(CString(theApp.m_client.GetLastError().c_str()));
    }
}

void CMainDlg::OnLbnSelchangeFriendList() {
    int index = m_listFriends.GetCurSel();
    if (index == LB_ERR) {
        m_selectedFriendId = -1;
        m_listMessages.DeleteAllItems();  // 清空消息列表
        m_editFriendInfo.SetWindowText(_T("未选择好友"));
        return;
    }

    m_selectedFriendId = (int)m_listFriends.GetItemData(index);
    LoadMessages(m_selectedFriendId);
    ShowFriendInfo(m_selectedFriendId);
}

void CMainDlg::LoadMessages(int friendId) {
    m_listMessages.DeleteAllItems();  // 清空列表

    auto messages = theApp.m_client.GetMessages(friendId);
    for (int i = 0; i < messages.size(); ++i) {
        // 确保每条消息有3个字段：[发送者, 内容, 时间]
        if (messages[i].size() < 3) {
            OutputDebugString(_T("错误：消息字段不完整\n"));
            continue;
        }

        // 插入一行，并设置所有列数据
        m_listMessages.InsertItem(3*i, UTF8ToCString(messages[i][0].c_str())); // 时间列
        m_listMessages.InsertItem(3*i+1, UTF8ToCString(messages[i][1].c_str()));    // 发送者列
        m_listMessages.InsertItem(3*i+2, UTF8ToCString(messages[i][2].c_str()));     // 内容列

    }

    // 自动滚动到最后一条
    if (m_listMessages.GetItemCount() > 0) {
        m_listMessages.EnsureVisible(m_listMessages.GetItemCount() - 1, FALSE);
    }
}

void CMainDlg::ShowFriendInfo(int friendId) {
    auto info = theApp.m_client.GetUserInfo(friendId);
    CString text;

    if (info.size() >= 4) { // 确保至少有性别、年龄、星座、爱好
        text.Format(_T("%s | %s岁 | %s | %s"),
            !info[0].empty() ? UTF8ToCString(info[0]) : _T("未知性别"),  // [0]性别
            !info[1].empty() ? UTF8ToCString(info[1]) : _T("0"),        // [1]年龄
            !info[2].empty() ? UTF8ToCString(info[2]) : _T("未知星座"), // [2]星座
            !info[3].empty() ? UTF8ToCString(info[3]) : _T("无"));
    }
    else {
        text = _T("信息加载失败");
    }

    m_editFriendInfo.SetWindowText(text);
}

void CMainDlg::OnBnClickedToUpdate() {
    CUpdateDlg updateDlg(this);
    updateDlg.DoModal();
}

void CMainDlg::OnBnClickedToRequests() {
    CRequestsDlg requestsDlg(this);
    if (requestsDlg.DoModal() == IDOK) {
        LoadFriends(); // 刷新好友列表
    }
}

void CMainDlg::OnEnChangeMyun()
{
    // TODO:  如果该控件是 RICHEDIT 控件，它将不
    // 发送此通知，除非重写 CDialogEx::OnInitDialog()
    // 函数并调用 CRichEditCtrl().SetEventMask()，
    // 同时将 ENM_CHANGE 标志“或”运算到掩码中。

    // TODO:  在此添加控件通知处理程序代码
}
