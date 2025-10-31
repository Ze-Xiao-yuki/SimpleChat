// RequestsDlg.cpp
#include "pch.h"
#include "RequestsDlg.h"
#include "SimpleClient.h"
#include "ProtocolHelper.h"

IMPLEMENT_DYNAMIC(CRequestsDlg, CDialogEx)

CRequestsDlg::CRequestsDlg(CWnd* pParent) : CDialogEx(IDD_REQUESTS, pParent) {}
CRequestsDlg::~CRequestsDlg() {}

void CRequestsDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_FRIENDS, m_editFriendName);
    DDX_Control(pDX, IDC_REQUESTS, m_listRequests);
    DDX_Control(pDX, IDC_REQUEST_ERROR, m_listError);
}

BEGIN_MESSAGE_MAP(CRequestsDlg, CDialogEx)
    ON_BN_CLICKED(IDC_SEND_REQUEST, &CRequestsDlg::OnBnClickedSendRequest)
    ON_BN_CLICKED(IDOK, &CRequestsDlg::OnBnClickedOk)
    ON_BN_CLICKED(IDC_REJECT, &CRequestsDlg::OnBnClickedReject)
    ON_WM_CLOSE()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CRequestsDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    LoadRequests();
    return TRUE;
}
BOOL CRequestsDlg::OnEraseBkgnd(CDC* pDC) {
    CRect rect;
    GetClientRect(&rect);

    TRIVERTEX vert[2] = {
   {0, 0, 255 << 8, 110 << 8, 140 << 8, 0},      // 顶部珊瑚粉 (FF6E8C)
   {rect.right, rect.bottom, 220 << 8, 80 << 8, 100 << 8, 0}  // 底部玫瑰红 (DC5064)
    };

    GRADIENT_RECT gRect = { 0, 1 };
    pDC->GradientFill(vert, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
    return TRUE;
}
void CRequestsDlg::LoadRequests() {
    m_listRequests.ResetContent();
    auto requests = theApp.m_client.GetRequests();

    for (const auto& req : requests) {
        CString entry;
        entry.Format(_T("%s (ID:%d)"), CString(req.second.c_str()), req.first);
        int index = m_listRequests.AddString(entry);
        m_listRequests.SetItemData(index, req.first);
    }
}

void CRequestsDlg::OnBnClickedSendRequest() {
    CString friendName;
    m_editFriendName.GetWindowText(friendName);

    if (friendName.IsEmpty()) {
        m_listError.AddString(_T("请输入好友用户名"));
        return;
    }

    // 禁用按钮防止重复点击
    GetDlgItem(IDC_SEND_REQUEST)->EnableWindow(FALSE);
    CWaitCursor wait; // 显示等待光标

    CT2A pszFriendName(friendName, CP_UTF8);
    bool success = theApp.m_client.SendFriendRequest(std::string(pszFriendName));

    // 恢复按钮状态
    GetDlgItem(IDC_SEND_REQUEST)->EnableWindow(TRUE);
    if (m_sentRequests.find(std::string(pszFriendName)) != m_sentRequests.end()) {
        m_listError.AddString(_T("已向该用户发送过请求，请等待回应"));
        return;
    }

    if (success) {
        m_sentRequests.insert(std::string(pszFriendName));
        m_listError.AddString(_T("请求已发送"));
        m_editFriendName.SetWindowText(_T(""));
    }
    else {
        CString errMsg = _T("发送失败: ") +
            CString(theApp.m_client.GetLastError().c_str());
        m_listError.AddString(errMsg);
    }
}

void CRequestsDlg::OnBnClickedOk() {
    int reqId = GetSelectedRequestId();
    if (reqId == -1) {
        m_listError.AddString(_T("请选择要处理的好友请求"));
        return;
    }

    if (theApp.m_client.RespondToRequest(reqId, true)) {
        m_listError.AddString(_T("已接受好友请求"));
        LoadRequests();
    }
    else {
        m_listError.AddString(StdStrToCString(theApp.m_client.GetLastError()));
    }
}

void CRequestsDlg::OnBnClickedReject() {
    int reqId = GetSelectedRequestId();
    if (reqId == -1) {
        m_listError.AddString(_T("请选择要处理的好友请求"));
        return;
    }

    if (theApp.m_client.RespondToRequest(reqId, false)) {
        m_listError.AddString(_T("已拒绝好友请求"));
        LoadRequests();
    }
    else {
        m_listError.AddString(CA2T(theApp.m_client.GetLastError().c_str()));
    }
}

int CRequestsDlg::GetSelectedRequestId() {
    int index = m_listRequests.GetCurSel();
    if (index == LB_ERR) return -1;
    return (int)m_listRequests.GetItemData(index);
}