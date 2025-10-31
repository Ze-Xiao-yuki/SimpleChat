//// LoginDlg.cpp
//#include "pch.h"
//#include "LoginDlg.h"
//#include "RegisterDlg.h"
//#include "MainDlg.h"
//#include "SimpleClient.h"
//
//IMPLEMENT_DYNAMIC(CLoginDlg, CDialogEx)
//
//CLoginDlg::CLoginDlg(CWnd* pParent) : CDialogEx(IDD_LOGIN, pParent) {}
//CLoginDlg::~CLoginDlg() {}
//
//void CLoginDlg::DoDataExchange(CDataExchange* pDX) {
//    CDialogEx::DoDataExchange(pDX);
//    DDX_Control(pDX, IDC_LOGIN_UN, m_editUsername);
//    DDX_Control(pDX, IDC_LOGIN_PASS, m_editPassword);
//    DDX_Control(pDX, IDC_STATIC_ERROR, m_staticError);
//}
//
//BEGIN_MESSAGE_MAP(CLoginDlg, CDialogEx)
//    ON_BN_CLICKED(IDC_LOGIN, &CLoginDlg::OnBnClickedLogin)
//    ON_BN_CLICKED(IDC_TO_REG, &CLoginDlg::OnBnClickedToRegister)
//END_MESSAGE_MAP()
//
//BOOL CLoginDlg::OnInitDialog() {
//    CDialogEx::OnInitDialog();
//    m_editPassword.SetPasswordChar('*');
//    m_staticError.ShowWindow(SW_HIDE);
//    return TRUE;
//}
//
//void CLoginDlg::OnBnClickedLogin() {
//    CString username, password;
//    m_editUsername.GetWindowText(username);
//    m_editPassword.GetWindowText(password);
//        if (!theApp.m_client.IsConnected()) {
//            m_staticError.SetWindowText(_T("与服务端连接已断开，请重新连接"));
//            m_staticError.ShowWindow(SW_SHOW);
//            return; // 提前返回
//        }
//    if (username.IsEmpty() || password.IsEmpty()) {
//        m_staticError.SetWindowText(_T("用户名密码不能为空"));
//        m_staticError.ShowWindow(SW_SHOW);
//        return;
//    }
//
//    // 安全转换：CString -> std::string
//    CT2A pszUsername(username, CP_UTF8);
//    CT2A pszPassword(password, CP_UTF8);
//    std::string strUsername(pszUsername);
//    std::string strPassword(pszPassword);
//
//    if (theApp.m_client.Login(strUsername, strPassword)) {
//        theApp.m_client.SetCurrentUsername(strUsername);
//        EndDialog(IDOK); // 登录成功，关闭对话框
//    }
//    else {
//        CString errorDetail(theApp.m_client.GetLastError().c_str());
//        AfxMessageBox(_T("登录失败: 账号或密码错误") + errorDetail, MB_ICONERROR);
//    }
//}
//
//void CLoginDlg::OnBnClickedToRegister() {
//    CRegisterDlg regDlg(this);
//    if (regDlg.DoModal() == IDOK) {
//        m_editUsername.SetWindowText(regDlg.GetUsername());
//    }
//}
// LoginDlg.cpp
#include "pch.h"
#include "LoginDlg.h"
#include "RegisterDlg.h"
#include "MainDlg.h"
#include "SimpleClient.h"
#pragma comment(lib,"gdiplus.lib")
IMPLEMENT_DYNAMIC(CLoginDlg, CDialogEx)

//CLoginDlg::CLoginDlg(CWnd* pParent) : CDialogEx(IDD_LOGIN, pParent)
//{
//    m_pBgImage = NULL;
//}

CLoginDlg::~CLoginDlg()
{
    if (m_pBgImage != NULL)
    {
        delete m_pBgImage;
        m_pBgImage = NULL;
    }
    m_btnNormalBrush.DeleteObject();
    m_btnHoverBrush.DeleteObject();
    m_btnPressedBrush.DeleteObject();
}

void CLoginDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_LOGIN_UN, m_editUsername);
    DDX_Control(pDX, IDC_LOGIN_PASS, m_editPassword);
    DDX_Control(pDX, IDC_STATIC_ERROR, m_staticError);
}

BEGIN_MESSAGE_MAP(CLoginDlg, CDialogEx)
    ON_BN_CLICKED(IDC_LOGIN, &CLoginDlg::OnBnClickedLogin)
    ON_BN_CLICKED(IDC_TO_REG, &CLoginDlg::OnBnClickedToRegister)
    ON_WM_CTLCOLOR()
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_EN_CHANGE(IDC_LOGIN_UN, &CLoginDlg::OnEnChangeLoginUn)
    ON_WM_DRAWITEM()
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(WM_MOUSELEAVE, &CLoginDlg::OnMouseLeave)
END_MESSAGE_MAP()
CLoginDlg::CLoginDlg(CWnd* pParent) : CDialogEx(IDD_LOGIN, pParent) {
    m_pBgImage = NULL;
    m_bLoginHover = FALSE;
    m_bRegisterHover = FALSE;
    
    // 初始化按钮画刷
    m_btnNormalBrush.CreateSolidBrush(RGB(0, 90, 160));   // 正常状态
    m_btnHoverBrush.CreateSolidBrush(RGB(0, 110, 190));    // 悬停状态
    m_btnPressedBrush.CreateSolidBrush(RGB(0, 70, 130));  // 按下状态
}
BOOL CLoginDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    m_editPassword.SetPasswordChar('*');
    m_staticError.ShowWindow(SW_HIDE);
    GetDlgItem(IDC_LOGIN)->ModifyStyle(0, BS_OWNERDRAW);
    GetDlgItem(IDC_TO_REG)->ModifyStyle(0, BS_OWNERDRAW);
    // 加载背景图片
    CString strBmpPath = _T(".\\res\\qq2.jpg");  // 图片路径
    m_pBgImage = new CImage();
    if (m_pBgImage != NULL)
    {
        if (FAILED(m_pBgImage->Load(strBmpPath)))
        {
            delete m_pBgImage;
            m_pBgImage = NULL;
        }
    }

    return TRUE;
}

void CLoginDlg::OnBnClickedLogin() {
    CString username, password;
    m_editUsername.GetWindowText(username);
    m_editPassword.GetWindowText(password);
    if (!theApp.m_client.IsConnected()) {
        m_staticError.SetWindowText(_T("与服务端连接已断开，请重新连接"));
        m_staticError.ShowWindow(SW_SHOW);
        return; // 提前返回
    }
    if (username.IsEmpty() || password.IsEmpty()) {
        AfxMessageBox(_T("用户名和密码不能为空"), MB_OK | MB_ICONWARNING);
        return;
    }

    // 安全转换：CString -> std::string
    CT2A pszUsername(username, CP_UTF8);
    CT2A pszPassword(password, CP_UTF8);
    std::string strUsername(pszUsername);
    std::string strPassword(pszPassword);

    if (theApp.m_client.Login(strUsername, strPassword)) {
        theApp.m_client.SetCurrentUsername(strUsername);
        EndDialog(IDOK); // 登录成功，关闭对话框
    }
    else {
        CString errorDetail(theApp.m_client.GetLastError().c_str());
        AfxMessageBox(_T("登录失败: 账号或密码错误") + errorDetail, MB_ICONERROR);
    }
}

void CLoginDlg::OnBnClickedToRegister() {
    CRegisterDlg regDlg(this);
    if (regDlg.DoModal() == IDOK) {
        m_editUsername.SetWindowText(regDlg.GetUsername());
    }
}

HBRUSH CLoginDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_DLG || nCtlColor == CTLCOLOR_STATIC)
    {
        pDC->SetBkMode(TRANSPARENT);
        return (HBRUSH)GetStockObject(NULL_BRUSH);
    }

    return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
}

BOOL CLoginDlg::OnEraseBkgnd(CDC* pDC)
{
    if (m_pBgImage != NULL)
    {
        CRect rect;
        GetClientRect(&rect);

        // 绘制背景图片
        m_pBgImage->Draw(pDC->GetSafeHdc(), rect);
        return TRUE;
    }

    return CDialogEx::OnEraseBkgnd(pDC);
}

void CLoginDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}
void CLoginDlg::OnEnChangeLoginUn()
{
    // TODO:  如果该控件是 RICHEDIT 控件，它将不
    // 发送此通知，除非重写 CDialogEx::OnInitDialog()
    // 函数并调用 CRichEditCtrl().SetEventMask()，
    // 同时将 ENM_CHANGE 标志“或”运算到掩码中。

    // TODO:  在此添加控件通知处理程序代码
}
void CLoginDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct) {
    if (nIDCtl == IDC_LOGIN || nIDCtl == IDC_TO_REG) {
        CDC* pDC = CDC::FromHandle(lpDrawItemStruct->hDC);
        CRect rect = lpDrawItemStruct->rcItem;
        UINT state = lpDrawItemStruct->itemState;
        
        // 确定按钮状态
        BOOL bPressed = (state & ODS_SELECTED);
        BOOL bHover = (nIDCtl == IDC_LOGIN) ? m_bLoginHover : m_bRegisterHover;
        
        // 填充背景
        if (bPressed) {
            pDC->FillRect(rect, &m_btnPressedBrush);
        } 
        else if (bHover) {
            pDC->FillRect(rect, &m_btnHoverBrush);
        } 
        else {
            pDC->FillRect(rect, &m_btnNormalBrush);
        }
        
        // 绘制边框
        CPen pen(PS_SOLID, 1, RGB(0, 90, 160));
        CPen* pOldPen = pDC->SelectObject(&pen);
        pDC->RoundRect(rect, CPoint(8, 8));
        pDC->SelectObject(pOldPen);
        
        // 绘制文本
        CString strText;
        GetDlgItem(nIDCtl)->GetWindowText(strText);
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(RGB(25, 255, 255));
        
        CFont* pOldFont = pDC->SelectObject(GetFont());
        pDC->DrawText(strText, rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        pDC->SelectObject(pOldFont);
        
        return;
    }
    
    CDialogEx::OnDrawItem(nIDCtl, lpDrawItemStruct);
}
// 鼠标移动处理
void CLoginDlg::OnMouseMove(UINT nFlags, CPoint point) {
    CRect loginRect, registerRect;
    GetDlgItem(IDC_LOGIN)->GetWindowRect(&loginRect);
    GetDlgItem(IDC_TO_REG)->GetWindowRect(&registerRect);
    ScreenToClient(&loginRect);
    ScreenToClient(&registerRect);

    BOOL bLoginHover = loginRect.PtInRect(point);
    BOOL bRegisterHover = registerRect.PtInRect(point);

    if (bLoginHover != m_bLoginHover || bRegisterHover != m_bRegisterHover) {
        m_bLoginHover = bLoginHover;
        m_bRegisterHover = bRegisterHover;

        // 触发重绘
        GetDlgItem(IDC_LOGIN)->Invalidate();
        GetDlgItem(IDC_TO_REG)->Invalidate();

        // 跟踪鼠标离开
        TRACKMOUSEEVENT tme;
        tme.cbSize = sizeof(TRACKMOUSEEVENT);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = m_hWnd;
        TrackMouseEvent(&tme);
    }

    CDialogEx::OnMouseMove(nFlags, point);
}

// 鼠标离开处理
LRESULT CLoginDlg::OnMouseLeave(WPARAM wParam, LPARAM lParam) {
    if (m_bLoginHover || m_bRegisterHover) {
        m_bLoginHover = FALSE;
        m_bRegisterHover = FALSE;
        GetDlgItem(IDC_LOGIN)->Invalidate();
        GetDlgItem(IDC_TO_REG)->Invalidate();
    }
    return 0;
}