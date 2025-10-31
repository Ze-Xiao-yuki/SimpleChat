// UpdateDlg.cpp
#include "pch.h"
#include "UpdateDlg.h"
#include "SimpleClient.h"
#include "ProtocolHelper.h"

IMPLEMENT_DYNAMIC(CUpdateDlg, CDialogEx)

CUpdateDlg::CUpdateDlg(CWnd* pParent) : CDialogEx(IDD_UPDATE, pParent) {}
CUpdateDlg::~CUpdateDlg() {}

void CUpdateDlg::DoDataExchange(CDataExchange* pDX) {
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_UP_GENDER, m_comboGender);
    DDX_Control(pDX, IDC_UP_AGE, m_editAge);
    DDX_Control(pDX, IDC_UP_ZODIAC, m_comboZodiac);
    DDX_Control(pDX, IDC_UP_HOBBY, m_editHobby);
}

BEGIN_MESSAGE_MAP(CUpdateDlg, CDialogEx)
    ON_BN_CLICKED(IDC_UPDATE, &CUpdateDlg::OnBnClickedUpdate)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CUpdateDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    // 初始化下拉框
    m_comboGender.AddString(_T("男"));
    m_comboGender.AddString(_T("女"));

    const CString zodiacs[] = { _T("白羊座"), _T("金牛座"), _T("双子座"), _T("巨蟹座"),
                              _T("狮子座"), _T("处女座"), _T("天秤座"), _T("天蝎座"),
                              _T("射手座"), _T("摩羯座"), _T("水瓶座"), _T("双鱼座") };
    for (const auto& zodiac : zodiacs) {
        m_comboZodiac.AddString(zodiac);
    }

    LoadCurrentInfo();
    return TRUE;
}
BOOL CUpdateDlg::OnEraseBkgnd(CDC* pDC) {
    CRect rect;
    GetClientRect(&rect);

    TRIVERTEX vert[2] = {
       {0, 0, 0 << 8, 150 << 8, 255 << 8, 0},        // 顶部天蓝 (0096FF)
       {rect.right, rect.bottom, 0 << 8, 70 << 8, 180 << 8, 0}     // 底部深海 (0046B4)
    };

    GRADIENT_RECT gRect = { 0, 1 };
    pDC->GradientFill(vert, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
    return TRUE;
}
void CUpdateDlg::LoadCurrentInfo() {
    auto info = theApp.m_client.GetCurrentUserInfo();
    if (info.size() >= 6) {
        m_comboGender.SelectString(-1, CA2T(info[2].c_str()));
        m_editAge.SetWindowText(CA2T(info[3].c_str()));
        m_comboZodiac.SelectString(-1, CA2T(info[4].c_str()));
        m_editHobby.SetWindowText(CA2T(info[5].c_str()));
    }
}

void CUpdateDlg::OnBnClickedUpdate() {
    CString gender, age, zodiac, hobby;
    int genderSel = m_comboGender.GetCurSel();
    if (genderSel != CB_ERR) {
        m_comboGender.GetLBText(genderSel, gender);
    }
    int zodiacSel = m_comboZodiac.GetCurSel();
    if (zodiacSel != CB_ERR) {
        m_comboZodiac.GetLBText(zodiacSel, zodiac);
    }
    m_editAge.GetWindowText(age);
    m_editHobby.GetWindowText(hobby);

    // 处理空值
    if (age.IsEmpty()) age = _T("0");
    if (hobby.IsEmpty()) hobby = _T("无");

    std::vector<std::string> profileData = {
        CStrToUTF8(gender),
        CStrToUTF8(age),
        CStrToUTF8(zodiac),
        CStrToUTF8(hobby)
    };

    if (theApp.m_client.UpdateProfile(profileData)) {
        CDialogEx::OnOK();
    }
    else {
        AfxMessageBox(CA2T(theApp.m_client.GetLastError().c_str(), CP_UTF8));
    }
}