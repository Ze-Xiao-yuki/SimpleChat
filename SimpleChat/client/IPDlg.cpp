// IPDlg.cpp
#include "pch.h"
#include "IPDlg.h"
#include "LoginDlg.h"
#include "SimpleClient.h"

IMPLEMENT_DYNAMIC(CIPDlg, CDialogEx)

CIPDlg::CIPDlg(CWnd* pParent) : CDialogEx(IDD_IP, pParent) {}
CIPDlg::~CIPDlg() {}

void CIPDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_IP1, m_editIP1);
    DDX_Control(pDX, IDC_IP2, m_editIP2);
    DDX_Control(pDX, IDC_IP3, m_editIP3);
    DDX_Control(pDX, IDC_IP4, m_editIP4);
    DDX_Control(pDX, IDC_IP_ERROR, m_listError);
}
BEGIN_MESSAGE_MAP(CIPDlg, CDialogEx)
    ON_BN_CLICKED(IDC_CONNECT, &CIPDlg::OnBnClickedConnect) 
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CIPDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    m_editIP1.SetLimitText(3);
    m_editIP2.SetLimitText(3);
    m_editIP3.SetLimitText(3);
    m_editIP4.SetLimitText(3);
    return TRUE;
}
BOOL CIPDlg::OnEraseBkgnd(CDC* pDC) {
    CRect rect;
    GetClientRect(&rect);
    TRIVERTEX vert[2] = {
        // 顶部：荧光薄荷 (A0FFD0)
        {0, 0, 160 << 8, 255 << 8, 208 << 8, 0},
        // 底部：深湖绿 (00A36C)
        {rect.right, rect.bottom, 0 << 8, 163 << 8, 108 << 8, 0}
    };

    GRADIENT_RECT gRect = { 0, 1 };
    pDC->GradientFill(vert, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
    return TRUE;
}
void CIPDlg::OnBnClickedConnect() {
    if (!ValidateIP()) return;

    CString strIP = BuildIPString();
    m_listError.ResetContent();

    // 安全转换：CString -> std::string
    CT2A pszIP(strIP, CP_UTF8);
    std::string ipAddress(pszIP);  // 显式构造std::string

    if (theApp.m_client.Connect(ipAddress)) {  // 现在传递正确的std::string
        CLoginDlg loginDlg;
        if (loginDlg.DoModal() == IDOK) {
            CDialogEx::OnOK();  // 连接并登录成功，关闭IP对话框
        }
    }
    else {
        CString errMsg = _T("连接失败: ") +
            CString(CA2T(theApp.m_client.GetLastError().c_str(), CP_UTF8));
        m_listError.AddString(errMsg);
    }
}

bool CIPDlg::ValidateIP() {
    CString parts[4];
    m_editIP1.GetWindowText(parts[0]);
    m_editIP2.GetWindowText(parts[1]);
    m_editIP3.GetWindowText(parts[2]);
    m_editIP4.GetWindowText(parts[3]);

    for (int i = 0; i < 4; i++) {
        if (parts[i].IsEmpty()) {
            m_listError.AddString(_T("所有IP段必须填写"));
            return false;
        }
        int num = _ttoi(parts[i]);
        if (num < 0 || num > 255) {
            m_listError.AddString(_T("IP段必须在0-255之间"));
            return false;
        }
    }
    return true;
}

CString CIPDlg::BuildIPString() {
    CString parts[4];
    m_editIP1.GetWindowText(parts[0]);
    m_editIP2.GetWindowText(parts[1]);
    m_editIP3.GetWindowText(parts[2]);
    m_editIP4.GetWindowText(parts[3]);
    return parts[0] + _T(".") + parts[1] + _T(".") + parts[2] + _T(".") + parts[3];
}