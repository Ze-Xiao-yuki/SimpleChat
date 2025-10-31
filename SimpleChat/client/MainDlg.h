// MainDlg.h
#pragma once
#include "afxdialogex.h"

class CMainDlg : public CDialogEx {
    DECLARE_DYNAMIC(CMainDlg)
public:
    CMainDlg(CWnd* pParent = nullptr);
    virtual ~CMainDlg();
    enum { IDD = IDD_MAIN };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    CListBox m_listFriends;
    CListCtrl m_listMessages;
    CEdit m_editMessage; 
    CEdit m_editFriendInfo;
    CEdit m_editMyUN;
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnBnClickedSend();
    afx_msg void OnBnClickedToUpdate();
    afx_msg void OnBnClickedToRequests();
    afx_msg void OnLbnSelchangeFriendList();
    DECLARE_MESSAGE_MAP()
private:
    int m_selectedFriendId = -1;
    void CMainDlg::UpdateUserInfo();
    void LoadFriends();
    void LoadMessages(int friendId);
    void ShowFriendInfo(int friendId);
    void RefreshMessages();
public:
    afx_msg void OnEnChangeMyun();
};