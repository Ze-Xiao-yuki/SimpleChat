//NetworkService.cpp
#include "NetworkService.h"
#include "DatabaseManager.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <ws2tcpip.h> // 用于 inet_ntop
#include <unordered_map>

thread_local SOCKET NetworkService::currentClientSocket_ = INVALID_SOCKET;

// 辅助函数：获取IP字符串
static std::string getIPString(const sockaddr_in& addr) {
    char ipStr[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(addr.sin_addr), ipStr, INET_ADDRSTRLEN);
    return std::string(ipStr);
}

NetworkService::NetworkService(int port, const std::string& dbPath)
    : dbManager_(dbPath), running_(false), serverSocket_(INVALID_SOCKET), port_(port) {

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("WSAStartup failed");
    }

    serverSocket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket_ == INVALID_SOCKET) {
        WSACleanup();
        throw std::runtime_error("Socket creation failed");
    }

    // 设置端口复用
    int reuse = 1;
    if (setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse))) {
        closesocket(serverSocket_);
        WSACleanup();
        throw std::runtime_error("Set socket option failed");
    }

    sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(serverSocket_, (sockaddr*)&serverAddr, sizeof(serverAddr))) {
            closesocket(serverSocket_);
            WSACleanup();
            throw std::runtime_error("Bind failed on port " + std::to_string(port));
        }

    if (listen(serverSocket_, 5)) {
        closesocket(serverSocket_);
        WSACleanup();
        throw std::runtime_error("Listen failed");
    }
}

NetworkService::~NetworkService() {
    stop();
}

void NetworkService::start() {
    if (running_) return;

    running_ = true;
    std::cout << "服务器启动，监听端口: " << port_ << std::endl;

    while (running_) {
        SOCKET clientSocket = accept(serverSocket_, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) {
            if (running_) {
                std::cerr << "Accept error: " << WSAGetLastError() << std::endl;
            }
            continue;
        }

        sockaddr_in clientAddr;
        int addrLen = sizeof(clientAddr);
        getpeername(clientSocket, (sockaddr*)&clientAddr, &addrLen);
        std::cout << "客户端连接: " << getIPString(clientAddr) << std::endl;

        std::thread(&NetworkService::clientThread, clientSocket, this).detach();
    }
}

void NetworkService::stop() {
    if (!running_) return;

    running_ = false;

    // 创建临时容器保存需要关闭的socket
    std::vector<SOCKET> socketsToClose;
    {
        std::lock_guard<std::mutex> lock(usersMutex_);
        for (const auto& pair : loggedInUsers_) {
            socketsToClose.push_back(pair.first);
        }
        loggedInUsers_.clear();
    }

    // 在锁外关闭所有socket
    for (SOCKET sock : socketsToClose) {
        shutdown(sock, SD_BOTH);
        closesocket(sock);
    }

    closesocket(serverSocket_);
    WSACleanup();
    std::cout << "服务器已安全停止" << std::endl;
}

void NetworkService::clientThread(SOCKET clientSocket, NetworkService* service) {
    currentClientSocket_ = clientSocket;

    char buffer[4096];
    std::string commandBuffer;
    bool clientConnected = true;

    DWORD timeout = 500;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    while (clientConnected && service->running_) {
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error == WSAETIMEDOUT) continue;

            std::cerr << "客户端异常断开 (错误码: " << error << ")" << std::endl;
            break;
        }
        else if (bytesReceived == 0) {
            std::cout << "客户端正常断开" << std::endl;
            break;
        }

        // ===== 修正后的数据验证逻辑 =====
        bool hasInvalidChar = false;
        for (int i = 0; i < bytesReceived; ++i) {
            unsigned char c = buffer[i];
            // 基础检查：只过滤真正的非法控制字符
            // 允许：所有可打印字符、换行符、分隔符
            if (c < 32 && c != '\r' && c != '\n' && c != '\t') {
                std::cerr << "发现控制字符: 0x" << std::hex << static_cast<int>(c)
                    << " 位置: " << i << std::dec << std::endl;
                hasInvalidChar = true;
                break;
            }
        }

        if (hasInvalidChar) {
            std::cerr << "发现非法控制字符，断开连接" << std::endl;
            send(clientSocket, "ERROR|INVALID_CONTROL_CHAR", 26, 0);
            break;
        }
        // ===== 结束验证逻辑 =====

        buffer[bytesReceived] = '\0';
        commandBuffer += buffer;

        size_t endPos = commandBuffer.find('\n');
        while (endPos != std::string::npos) {
            std::string fullCommand = commandBuffer.substr(0, endPos);
            commandBuffer.erase(0, endPos + 1);

            // 清理命令字符串（保留制表符等合法空白字符）
            fullCommand.erase(std::remove_if(fullCommand.begin(), fullCommand.end(),
                [](char c) { return c == '\r'; }), fullCommand.end());

            std::string response = service->processCommand(fullCommand);
            send(clientSocket, response.c_str(), response.size(), 0);

            endPos = commandBuffer.find('\n');
        }
    }

    {
        std::lock_guard<std::mutex> lock(service->usersMutex_);
        service->loggedInUsers_.erase(clientSocket);
    }
    closesocket(clientSocket);
}

int NetworkService::getCurrentUserId() const {
    std::lock_guard<std::mutex> lock(usersMutex_);
    auto it = loggedInUsers_.find(currentClientSocket_);
    return (it != loggedInUsers_.end()) ? it->second : -1;
}

std::string NetworkService::handleAddFriend(const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::cerr << "[ERROR] ADD_FRIEND需要1个参数" << std::endl;
        return Response::FAILED;
    }

    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        return Response::FAILED;
    }

    int targetUserId = dbManager_.getUserId(args[1]);
    if (targetUserId == -1) {
        return Response::FAILED;
    }

    if (dbManager_.isFriend(currentUserId, targetUserId)) {
        return Response::ALREADY_FRIENDS;
    }

    return dbManager_.createRequest(currentUserId, args[1])
        ? Response::SUCCESS : Response::FAILED;
}

std::string NetworkService::handleGetRequests(const std::vector<std::string>& args) {
    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        return Response::FAILED;
    }

    auto requests = dbManager_.getPendingRequests(currentUserId);
    if (requests.empty()) {
        return "NO_REQUESTS";
    }

    std::string response;
    for (const auto& req : requests) {
        response += std::to_string(req.first) + "|" + req.second + "|";
    }
    return response;
}

std::string NetworkService::handleRespondRequest(const std::vector<std::string>& args) {
    if (args.size() != 3) {
        std::cerr << "[ERROR] RESPOND_REQUEST需要2个参数" << std::endl;
        return Response::FAILED;
    }

    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        return Response::FAILED;
    }

    try {
        int fromUserId = std::stoi(args[1]);  // 修改：第二个参数是 from_user
        bool accept = (args[2] == "Y" || args[2] == "y");
        return dbManager_.processRequest(fromUserId, currentUserId, accept)
            ? Response::SUCCESS : Response::REQUEST_NOT_FOUND;
    }
    catch (...) {
        return Response::FAILED;
    }
}

std::string NetworkService::handleGetFriends(const std::vector<std::string>& args) {
    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        return Response::FAILED;
    }

    auto friends = dbManager_.getFriendList(currentUserId);
    if (friends.empty()) {
        return "NO_FRIENDS";
    }

    std::string response;
    for (int friendId : friends) {
        std::string username = dbManager_.getUsername(friendId);
        if (!username.empty()) {  // 只添加有效的用户名
            response += std::to_string(friendId) + "|" + username + "|";
        }
    }
    return response.empty() ? "NO_FRIENDS" : response;
}

// ============= 新增消息发送处理函数 =============
std::string NetworkService::handleSendMessage(const std::vector<std::string>& args) {
    if (args.size() != 3) {
        std::cerr << "[ERROR] SEND_MESSAGE需要2个参数（接收方ID和内容）" << std::endl;
        return Response::FAILED;
    }

    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        std::cerr << "[ERROR] 发送消息失败：用户未登录" << std::endl;
        return Response::FAILED;
    }

    try {
        int receiverId = std::stoi(args[1]);
        const std::string& content = args[2];

        if (content.length() > MAX_MESSAGE_LENGTH) {
            std::cerr << "[WARN] 消息过长：" << content.length() << "字节" << std::endl;
            return Response::MESSAGE_TOO_LONG;
        }

        std::string receiverName = dbManager_.getUsername(receiverId);
        if (receiverName.empty()) {
            std::cerr << "[ERROR] 无效的接收方ID：" << receiverId << std::endl;
            return Response::INVALID_RECEIVER;
        }

        if (!dbManager_.isFriend(currentUserId, receiverId)) {
            std::cerr << "[WARN] 非好友关系无法发送消息："
                << currentUserId << "->" << receiverId << std::endl;
            return Response::NOT_FRIENDS;
        }

        if (dbManager_.saveMessage(currentUserId, receiverId, content)) {
            std::cout << "[INFO] 消息已保存：" << currentUserId << "->"
                << receiverId << " 长度：" << content.length() << std::endl;
            return Response::SUCCESS;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[ERROR] 消息处理异常：" << e.what() << std::endl;
    }
    return Response::FAILED;
}

// ============= 新增消息查询处理函数 =============
std::string NetworkService::handleGetMessages(const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::cerr << "[ERROR] GET_MESSAGES需要1个参数（对方用户名）" << std::endl;
        return Response::FAILED;
    }

    int currentUserId = getCurrentUserId();
    if (currentUserId == -1) {
        return Response::FAILED;
    }

    int targetUserId = dbManager_.getUserId(args[1]);
    if (targetUserId == -1) {
        return Response::INVALID_RECEIVER;
    }

    auto messages = dbManager_.getMessages(currentUserId, targetUserId);
    if (messages.empty()) {
        return Response::NO_MESSAGES;
    }

    std::string response;
    for (const auto& msg : messages) {
        // 格式: <发送方>:<内容>:<时间>
        std::string sender = (std::stoi(msg[0]) == currentUserId) ? "You" : args[1];
        response += sender + ":" + msg[1] + ":" + msg[2] + "|"; // 添加时间信息
    }
    return response;
}

// 辅助函数：去除字符串首尾空白
static std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \r\n\t");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \r\n\t");
    return str.substr(first, (last - first + 1));
}

static std::string sanitizeCommand(const std::string& cmd) {
    std::string clean;
    for (unsigned char c : cmd) {  // 使用unsigned char
        if (c >= 32 && c <= 126 || c == '|') {  // 明确范围检查
            clean += c;
        }
    }
    return clean;
}

std::string NetworkService::processCommand(const std::string& cmd) {
    std::string cleanCmd;
    for (unsigned char c : cmd) {  // 使用unsigned char
        if (c >= 32 && c <= 126 || c == '|') {  // 可打印ASCII字符或分隔符
            cleanCmd += c;
        }
    }
    std::cout << "[协议审计] 清理后命令: \"" << cleanCmd << "\"" << std::endl;

    std::vector<std::string> args = splitCommand(cleanCmd);
    if (args.empty()) {
        std::cerr << "[协议错误] 空命令" << std::endl;
        return Response::FAILED;
    }

    std::cout << "=== 协议解析 ===" << std::endl;
    std::cout << "命令类型: \"" << args[0] << "\" (";
    for (char c : args[0]) printf("%02X ", static_cast<unsigned char>(c));
    std::cout << ")\n";

    std::cout << "参数列表 (" << (args.size() - 1) << "):";
    for (size_t i = 1; i < args.size(); ++i) {
        std::cout << " \"" << args[i] << "\"";
        std::cout << "(";
        for (char c : args[i]) printf("%02X ", static_cast<unsigned char>(c));
        std::cout << ")";
    }
    std::cout << std::endl;

    const std::string& commandType = args[0];
    try {
        if (commandType == Command::REGISTER) {
            if (args.size() != 7) {
                std::cerr << "[参数错误] REGISTER需要6个参数，收到" << (args.size() - 1) << std::endl;
                return Response::FAILED;
            }
            std::vector<std::string> userData(args.begin() + 1, args.end());
            return dbManager_.createUser(userData) ? Response::SUCCESS : Response::FAILED;
        }
        else if (commandType == Command::LOGIN) {
            if (args.size() != 3) {
                std::cerr << "[ERROR] LOGIN需要2个参数" << std::endl;
                return Response::FAILED;
            }

            int userId = dbManager_.getUserId(args[1]);
            if (userId == -1) {
                std::cerr << "[ERROR] 用户名不存在" << std::endl;
                return Response::FAILED;
            }

            if (dbManager_.validateUser(args[1], args[2])) {
                std::lock_guard<std::mutex> lock(usersMutex_);
                loggedInUsers_[currentClientSocket_] = userId;
                return Response::SUCCESS;
            }
            return Response::FAILED;
        }
        else if (commandType == Command::CONNECT) {
            return args.size() >= 2 ? Response::CONNECT_OK : Response::FAILED;
        }
        else if (commandType == Command::UPDATE_PROFILE) {
            if (args.size() != 5) {
                std::cerr << "[ERROR] UPDATE_PROFILE需要4个参数" << std::endl;
                return Response::FAILED;
            }

            int currentUserId = getCurrentUserId();
            if (currentUserId == -1) {
                std::cerr << "[ERROR] 用户未登录" << std::endl;
                return Response::FAILED;
            }

            std::vector<std::string> userInfo = dbManager_.getUserInfo(currentUserId);
            if (userInfo.size() < 2) {
                std::cerr << "[ERROR] 获取用户信息失败" << std::endl;
                return Response::FAILED;
            }

            std::vector<std::string> profileData = {
                userInfo[0], userInfo[1], args[1], args[2], args[3], args[4]
            };

            bool success = dbManager_.updateUser(currentUserId, profileData);
            return success ? Response::SUCCESS : Response::FAILED;
        }
        else if (commandType == Command::ADD_FRIEND) {
            return handleAddFriend(args);
        }
        else if (commandType == Command::GET_REQUESTS) {
            return handleGetRequests(args);
        }
        else if (commandType == Command::RESPOND_REQUEST) {
            return handleRespondRequest(args);
        }
        else if (commandType == Command::GET_FRIENDS) {
            return handleGetFriends(args);
        }
        else if (commandType == Command::SEND_MESSAGE) {
            return handleSendMessage(args);
        }
        else if (commandType == Command::GET_MESSAGES) {
            return handleGetMessages(args);
        }
        else if (commandType == Command::GET_USERINFO) {
            if (args.size() != 2) {
                std::cerr << "[ERROR] GET_USERINFO需要1个参数（用户ID）" << std::endl;
                return Response::FAILED;
            }

            int currentUserId = getCurrentUserId();
            if (currentUserId == -1) {
                return Response::FAILED;
            }

            try {
                int targetUserId = std::stoi(args[1]);
                auto userInfo = dbManager_.getUserInfo(targetUserId);
                if (userInfo.empty()) {
                    return Response::FAILED;
                }

                // 格式: username|gender|age|zodiac|hobbies
                std::string response;
                for (size_t i = 0; i < userInfo.size(); ++i) {
                    if (i >= 2) { // 跳过password字段
                        if (!response.empty()) response += "|";
                        response += userInfo[i];
                    }
                }
                return response;
            }
            catch (...) {
                return Response::FAILED;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[处理异常] " << e.what() << std::endl;
    }

    std::cerr << "[协议错误] 未知命令类型: \"" << commandType << "\"" << std::endl;
    std::cerr << "当前支持命令: [REGISTER, LOGIN, CONNECT, UPDATE_PROFILE, "
        << "ADD_FRIEND, GET_REQUESTS, RESPOND_REQUEST, GET_FRIENDS, "
        << "SEND_MESSAGE, GET_MESSAGES]" << std::endl;
    return Response::FAILED;
}

std::vector<std::string> NetworkService::splitCommand(const std::string& cmd) {
    std::vector<std::string> args;
    size_t start = 0;
    size_t end = cmd.find('|');

    // 第一个|前的部分就是命令类型
    if (end != std::string::npos) {
        args.push_back(cmd.substr(start, end - start)); // 保留REGISTER
        start = end + 1;
    }

    // 分割剩余参数
    while ((end = cmd.find('|', start)) != std::string::npos) {
        args.push_back(cmd.substr(start, end - start));
        start = end + 1;
    }
    args.push_back(cmd.substr(start)); // 最后一个参数

    return args;
}

void NetworkService::sendResponse(SOCKET client, const std::string& response) {
    send(client, response.c_str(), static_cast<int>(response.size()), 0);
}