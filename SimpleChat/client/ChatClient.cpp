// ChatClient.cpp
#include "pch.h"
#include "ChatClient.h"
#include "ProtocolHelper.h"
#include <WS2tcpip.h>
#include <sstream>

#pragma comment(lib, "ws2_32.lib")

ChatClient::ChatClient() : m_port(8889)
{
    InitializeWinSock();
}

ChatClient::~ChatClient()
{
    Disconnect();
    WSACleanup();
}

bool ChatClient::InitializeWinSock()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        m_lastError = "WSAStartup failed";
        return false;
    }
    return true;
}

bool ChatClient::Connect(const std::string& serverIP, int port)
{
    if (IsConnected()) Disconnect();

    m_serverIP = serverIP;
    m_port = port;

    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET)
    {
        m_lastError = "Socket creation failed";
        return false;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(m_port);
    inet_pton(AF_INET, m_serverIP.c_str(), &serverAddr.sin_addr);

    if (connect(m_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
    {
        m_lastError = "Connection failed to " + m_serverIP + ":" + std::to_string(m_port);
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
        return false;
    }

    return true;
}

void ChatClient::Disconnect()
{
    if (m_socket != INVALID_SOCKET)
    {
        shutdown(m_socket, SD_BOTH);
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
}

bool ChatClient::IsConnected() const
{
    return m_socket != INVALID_SOCKET;
}

std::string ChatClient::SendCommand(const std::string& cmd) {
    if (!IsConnected()) return Response::FAILED;

    // 发送时确保末尾有\n且为UTF-8
    std::string fullCmd = cmd + "\n";
    if (send(m_socket, fullCmd.c_str(), (int)fullCmd.size(), 0) == SOCKET_ERROR) {
        m_lastError = "Send failed";
        return Response::FAILED;
    }

    // 接收时显式按UTF-8处理
    char buffer[4096];
    int bytesReceived = recv(m_socket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived <= 0) return Response::FAILED;

    buffer[bytesReceived] = '\0';
    return std::string(buffer); // 保持原始UTF-8数据
}

bool ChatClient::TestConnection()
{
    std::string response = SendCommand(Command::CONNECT + "|ping");
    return response == Response::CONNECT_OK;
}

bool ChatClient::Login(const std::string& username, const std::string& password) {
    std::vector<std::string> parts = { Command::LOGIN, username, password };
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));
    return response == Response::SUCCESS;
}

bool ChatClient::Register(const std::vector<std::string>& userData) {
    if (userData.size() != 6) return false;
    std::vector<std::string> parts = { Command::REGISTER };
    parts.insert(parts.end(), userData.begin(), userData.end());
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));
    return response == Response::SUCCESS;
}

std::vector<std::string> ChatClient::GetFriends() {
    std::string response = SendCommand(Command::GET_FRIENDS);
    return ProtocolHelper::Split(response, '|');
}

bool ChatClient::SendMessage(int receiverId, const std::string& content) {
    std::vector<std::string> parts = {
        Command::SEND_MESSAGE,
        std::to_string(receiverId),
        content
    };
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));
    return response == Response::SUCCESS;
}

bool ChatClient::SendFriendRequest(const std::string& username) {
    // 设置socket接收超时（3秒）
    DWORD timeout = 3000;
    setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    std::vector<std::string> parts = { Command::ADD_FRIEND, username };
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));

    // 恢复默认超时
    timeout = 0;
    setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    return response == Response::SUCCESS;
}

bool ChatClient::RespondToRequest(int requestId, bool accept) {
    std::vector<std::string> parts = {
        Command::RESPOND_REQUEST,
        std::to_string(requestId),
        accept ? "Y" : "N"
    };
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));
    return response == Response::SUCCESS;
}

std::vector<std::string> ChatClient::GetCurrentUserInfo() {
    std::string response = SendCommand(Command::GET_USERINFO);
    if (response == Response::FAILED) {
        return {};
    }
    return ProtocolHelper::Split(response, '|');
}

std::vector<std::string> ChatClient::GetUserInfo(int userId) {
    std::vector<std::string> parts = {
        Command::GET_USERINFO,
        std::to_string(userId)
    };
    std::string response = SendCommand(ProtocolHelper::Join(parts, '|'));

    if (response == Response::FAILED || response.empty()) {
        return {};
    }
    return ProtocolHelper::Split(response, '|');
}

bool ChatClient::Reconnect() {
    Disconnect();
    return Connect(m_serverIP, m_port); // 重用已存储的IP和端口
}

bool ChatClient::UpdateProfile(const std::vector<std::string>& profileData) {
    std::string cmd = ProtocolHelper::Join(
        { Command::UPDATE_PROFILE,
         profileData[0], // 性别
         profileData[1], // 年龄
         profileData[2], // 星座
         profileData[3] }, // 爱好
        DELIMITER);
    return SendCommand(cmd) == Response::SUCCESS;
}

std::vector<std::pair<int, std::string>> ChatClient::GetRequests() {
    std::string response = SendCommand(Command::GET_REQUESTS);
    auto parts = ProtocolHelper::Split(response, DELIMITER);

    std::vector<std::pair<int, std::string>> requests;
    for (size_t i = 0; i < parts.size(); i += 2) {
        if (i + 1 >= parts.size()) break;
        requests.emplace_back(std::stoi(parts[i]), parts[i + 1]);
    }
    return requests;
}

std::vector<std::vector<std::string>> ChatClient::GetMessages(int targetUserId) {
    std::string cmd = ProtocolHelper::Join(
        { Command::GET_MESSAGES, std::to_string(targetUserId) }, '|');
    std::string response = SendCommand(cmd);

    // 调试：打印原始响应
    OutputDebugStringA(("服务器响应: " + response + "\n").c_str());

    if (response == Response::NO_MESSAGES) return {};

    auto allParts = ProtocolHelper::Split(response, '|');
    std::vector<std::vector<std::string>> messages;

    // 每组3个字段: [发送者, 内容, 时间]
    for (size_t i = 0; i < allParts.size(); i += 3) {
        if (i + 2 >= allParts.size()) break;
        messages.push_back({ allParts[i], allParts[i + 1], allParts[i + 2] });
    }
    return messages;
}

bool ChatClient::RespondRequest(int requestId, bool accept) {
    std::string cmd = ProtocolHelper::Join(
        { Command::RESPOND_REQUEST,
         std::to_string(requestId),
         accept ? "Y" : "N" },
        DELIMITER);
    return SendCommand(cmd) == Response::SUCCESS;
}