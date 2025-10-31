// UpdateDlg.h
#pragma once
#include "afxdialogex.h"

class CUpdateDlg : public CDialogEx {
    DECLARE_DYNAMIC(CUpdateDlg)
public:
    CUpdateDlg(CWnd* pParent = nullptr);
    virtual ~CUpdateDlg();
    enum { IDD = IDD_UPDATE };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    CComboBox m_comboGender;
    CEdit m_editAge;
    CComboBox m_comboZodiac;
    CEdit m_editHobby;

    afx_msg void OnBnClickedUpdate();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()
private:
    void LoadCurrentInfo();
};