// RegisterDlg.cpp
#include "pch.h"
#include "RegisterDlg.h"
#include "SimpleClient.h"

IMPLEMENT_DYNAMIC(CRegisterDlg, CDialogEx)

CRegisterDlg::CRegisterDlg(CWnd* pParent) : CDialogEx(IDD_REGISTER, pParent) {}
CRegisterDlg::~CRegisterDlg() {}

void CRegisterDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_REG_UN, m_editUsername);
    DDX_Control(pDX, IDC_REG_PASS, m_editPassword);
    DDX_Control(pDX, IDC_REG_GENDER, m_comboGender);
    DDX_Control(pDX, IDC_REG_AGE, m_editAge);
    DDX_Control(pDX, IDC_REG_ZODIAC, m_comboZodiac);
    DDX_Control(pDX, IDC_REG_HOBBY, m_editHobby);
    DDX_Control(pDX, IDC_ERRORLOG, m_listErrors);
}

BEGIN_MESSAGE_MAP(CRegisterDlg, CDialogEx)
    ON_BN_CLICKED(IDC_REGISTER, &CRegisterDlg::OnBnClickedRegister)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CRegisterDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    m_comboGender.AddString(_T("男"));
    m_comboGender.AddString(_T("女"));
    m_comboGender.SetCurSel(0);

    const CString zodiacs[] = { _T("白羊座"), _T("金牛座"), _T("双子座"), _T("巨蟹座"),
                              _T("狮子座"), _T("处女座"), _T("天秤座"), _T("天蝎座"),
                              _T("射手座"), _T("摩羯座"), _T("水瓶座"), _T("双鱼座") };
    for (const auto& zodiac : zodiacs) {
        m_comboZodiac.AddString(zodiac);
    }
    m_comboZodiac.SetCurSel(0);

    m_editPassword.SetPasswordChar('*');
    return TRUE;
}
BOOL CRegisterDlg::OnEraseBkgnd(CDC* pDC) {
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


void CRegisterDlg::OnBnClickedRegister() {
    if (!ValidateInput()) return;

    CString username, password, gender, age, zodiac, hobby;
    int genderSel = m_comboGender.GetCurSel();
    if (genderSel != CB_ERR) {
        m_comboGender.GetLBText(genderSel, gender); // 正确获取选中文本
    }
    else {
        gender = _T("男"); // 默认值
    }
    int zodiacSel = m_comboZodiac.GetCurSel();
    if (zodiacSel != CB_ERR) {
        m_comboZodiac.GetLBText(zodiacSel, zodiac);
    }
    else {
        zodiac = _T("白羊座"); // 默认值
    }
    m_editUsername.GetWindowText(username);
    m_editPassword.GetWindowText(password);
    m_editAge.GetWindowText(age);
    m_editHobby.GetWindowText(hobby);

    if (age.IsEmpty()) age = _T("0");
    if (hobby.IsEmpty()) hobby = _T("无");

    std::vector<std::string> userData = {
        CStrToUTF8(username),
        CStrToUTF8(password),
        CStrToUTF8(gender),
        CStrToUTF8(age),
        CStrToUTF8(zodiac),
        CStrToUTF8(hobby)
    };

    CWaitCursor wait;
    if (theApp.m_client.Register(userData)) {
        m_strUsername = username;
        EndDialog(IDOK);
    }
    else {
        CString(CA2T(theApp.m_client.GetLastError().c_str()));
    }
}

bool CRegisterDlg::ValidateInput() {
    m_listErrors.ResetContent();
    bool valid = true;

    CString username, password;
    m_editUsername.GetWindowText(username);
    m_editPassword.GetWindowText(password);

    if (username.IsEmpty()) {
        m_listErrors.AddString(_T("用户名不能为空"));
        valid = false;
    }
    if (password.IsEmpty()) {
        m_listErrors.AddString(_T("密码不能为空"));
        valid = false;
    }
    if (username.GetLength() < 4 || username.GetLength() > 20) {
        m_listErrors.AddString(_T("用户名长度需在4-20字符之间"));
        valid = false;
    }
    if (password.GetLength() < 6) {
        m_listErrors.AddString(_T("密码长度至少6位"));
        valid = false;
    }

    return valid;
}