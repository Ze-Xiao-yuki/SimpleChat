// IPDlg.h
#pragma once
#include "afxdialogex.h"

class CIPDlg : public CDialogEx {
    DECLARE_DYNAMIC(CIPDlg)
public:
    CIPDlg(CWnd* pParent = nullptr);
    virtual ~CIPDlg();
    enum { IDD = IDD_IP };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    CEdit m_editIP1;
    CEdit m_editIP2;
    CEdit m_editIP3;
    CEdit m_editIP4;
    CListBox m_listError;
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnBnClickedConnect();
    DECLARE_MESSAGE_MAP()
private:
    CString BuildIPString();
    bool ValidateIP();
};