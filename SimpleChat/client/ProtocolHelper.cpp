// ProtocolHelper.cpp
#include "pch.h"
#include "ProtocolHelper.h"

std::vector<std::string> ProtocolHelper::Split(const std::string& s, char delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0, end;
    while ((end = s.find(delimiter, start)) != std::string::npos) {
        tokens.push_back(s.substr(start, end - start));
        start = end + 1;
    }
    tokens.push_back(s.substr(start));
    return tokens;
}

std::string ProtocolHelper::Join(const std::vector<std::string>& parts, char delimiter) {
    std::string result;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i != 0) result += delimiter;
        result += parts[i];
    }
    return result;
}

bool ProtocolHelper::ValidateIP(const std::string& ip) {
    std::vector<std::string> parts = Split(ip, '.');
    if (parts.size() != 4) return false;
    for (const auto& part : parts) {
        try {
            int num = std::stoi(part);
            if (num < 0 || num > 255) return false;
        }
        catch (...) {
            return false;
        }
    }
    return true;
}