// RegisterDlg.h
#pragma once
#include "afxdialogex.h"

class CRegisterDlg : public CDialogEx {
    DECLARE_DYNAMIC(CRegisterDlg)
public:
    CRegisterDlg(CWnd* pParent = nullptr);
    virtual ~CRegisterDlg();
    CString GetUsername() const { return m_strUsername; }
    enum { IDD = IDD_REGISTER };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    CEdit m_editUsername;
    CEdit m_editPassword;
    CComboBox m_comboGender;
    CEdit m_editAge;
    CComboBox m_comboZodiac;
    CEdit m_editHobby;
    CListBox m_listErrors;

    afx_msg void OnBnClickedRegister();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()
private:
    CString m_strUsername;
    bool ValidateInput();
};