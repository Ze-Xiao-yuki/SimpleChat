// ProtocolHelper.h
#pragma once
#include <vector>
#include <string>

inline CString StdStrToCString(const std::string& str) {
    return CString(CA2T(str.c_str()));
}
inline std::string CStrToUTF8(const CString& str) {
    return std::string(CT2A(str, CP_UTF8));
}
// UTF-8 转 MFC可识别的CString
inline CString UTF8ToCString(const std::string& utf8) {
    int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, NULL, 0);
    wchar_t* wbuf = new wchar_t[len];
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, wbuf, len);
    CString result(wbuf);
    delete[] wbuf;
    return result;
}

// CString 转 UTF-8
inline std::string CStringToUTF8(const CString& str) {
    int len = WideCharToMultiByte(CP_UTF8, 0, str.GetString(), -1, NULL, 0, NULL, NULL);
    char* buf = new char[len];
    WideCharToMultiByte(CP_UTF8, 0, str.GetString(), -1, buf, len, NULL, NULL);
    std::string result(buf);
    delete[] buf;
    return result;
}
class ProtocolHelper {
public:
    static std::vector<std::string> Split(const std::string& s, char delimiter);
    static std::string Join(const std::vector<std::string>& parts, char delimiter);
    static bool ValidateIP(const std::string& ip);
};

