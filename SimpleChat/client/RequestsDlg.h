// RequestsDlg.h
#pragma once
#include "afxdialogex.h"
#include <set>

class CRequestsDlg : public CDialogEx {
    DECLARE_DYNAMIC(CRequestsDlg)
public:
    CRequestsDlg(CWnd* pParent = nullptr);
    virtual ~CRequestsDlg();
    enum { IDD = IDD_REQUESTS };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    CEdit m_editFriendName;
    CListBox m_listRequests;
    CListBox m_listError;

    afx_msg void OnBnClickedSendRequest();
    afx_msg void OnBnClickedOk();
    afx_msg void OnBnClickedReject();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()
private:
    void LoadRequests();
    int GetSelectedRequestId();
    std::set<std::string> m_sentRequests;
};