//// LoginDlg.h
//#pragma once
//#include "afxdialogex.h"
//
//class CLoginDlg : public CDialogEx {
//    DECLARE_DYNAMIC(CLoginDlg)
//public:
//    CLoginDlg(CWnd* pParent = nullptr);
//    virtual ~CLoginDlg();
//    enum { IDD = IDD_LOGIN };
//
//protected:
//    virtual void DoDataExchange(CDataExchange* pDX);
//    virtual BOOL OnInitDialog();
//
//    CEdit m_editUsername;
//    CEdit m_editPassword;
//    CStatic m_staticError;
//
//    afx_msg void OnBnClickedLogin();
//    afx_msg void OnBnClickedToRegister();
//
//    DECLARE_MESSAGE_MAP()
//};
// LoginDlg.h
#pragma once
#include "afxdialogex.h"
#include <atlimage.h>  // 添加CImage支持

class CLoginDlg : public CDialogEx {
    DECLARE_DYNAMIC(CLoginDlg)
public:
    CLoginDlg(CWnd* pParent = nullptr);
    virtual ~CLoginDlg();
    enum { IDD = IDD_LOGIN };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    HICON m_hIcon;
    CEdit m_editUsername;
    CEdit m_editPassword;
    CStatic m_staticError;
    CImage* m_pBgImage;  // 添加背景图片指针
    CBrush m_btnNormalBrush;
    CBrush m_btnHoverBrush;
    CBrush m_btnPressedBrush;
    BOOL m_bLoginHover;
    BOOL m_bRegisterHover;
    afx_msg void OnBnClickedLogin();
    afx_msg void OnBnClickedToRegister();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);  // 添加背景擦除消息处理
    afx_msg void OnPaint();  // 添加绘制消息处理
    afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnEnChangeLoginUn();
};