// ChatClient.h
#pragma once
#include <winsock2.h>
#include <string>
#include "ProtocolDefs.h"

class ChatClient {
public:
    ChatClient();
    ~ChatClient();

    bool Connect(const std::string& serverIP, int port = 8889);
    void Disconnect();
    bool IsConnected() const;
    bool Reconnect();

    // ºËÐÄ¹¦ÄÜ
    bool Login(const std::string& username, const std::string& password);
    bool Register(const std::vector<std::string>& userData);
    bool UpdateProfile(const std::vector<std::string>& profileData);
    bool SendMessage(int receiverId, const std::string& content);
    std::vector<std::string> GetFriends();
    std::vector<std::pair<int, std::string>> GetRequests();
    bool RespondRequest(int requestId, bool accept);
    std::vector<std::vector<std::string>> GetMessages(int targetUserId);

    std::string SendCommand(const std::string& cmd);
    std::string GetLastError() const { return m_lastError; }

    bool InitializeWinSock();
    bool TestConnection();
    bool SendFriendRequest(const std::string& username);
    bool RespondToRequest(int requestId, bool accept);
    std::vector<std::string> GetCurrentUserInfo();
    std::vector<std::string> GetUserInfo(int userId);

    void SetCurrentUsername(const std::string& username) {
        m_currentUsername = username;
    }
    const std::string& GetCurrentUsername() const {
        return m_currentUsername;
    }

private:
    SOCKET m_socket = INVALID_SOCKET;
    std::string m_serverIP;
    int m_port;
    mutable std::string m_lastError;
    std::string m_currentUsername;
};