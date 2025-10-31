//NetworkService.h
#ifndef NETWORK_SERVICE_H
#define NETWORK_SERVICE_H

#include <winsock2.h>
#include <string>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <thread>
#include "DatabaseManager.h"
#include "ProtocolDefs.h"

class NetworkService {
public:
    NetworkService(int port, const std::string& dbPath);
    ~NetworkService();

    void start();
    void stop();

private:
    SOCKET serverSocket_;
    DatabaseManager dbManager_;
    std::atomic<bool> running_;
    int port_;
    std::unordered_map<SOCKET, int> loggedInUsers_;
    mutable std::mutex usersMutex_;
    static thread_local SOCKET currentClientSocket_;
    const size_t MAX_MESSAGE_LENGTH = 4096;

    static void clientThread(SOCKET clientSocket, NetworkService* service);
    std::string processCommand(const std::string& cmd);
    std::vector<std::string> splitCommand(const std::string& cmd);
    void sendResponse(SOCKET client, const std::string& response);
    int getCurrentUserId() const;

    std::string handleAddFriend(const std::vector<std::string>& args);
    std::string handleGetRequests(const std::vector<std::string>& args);
    std::string handleRespondRequest(const std::vector<std::string>& args);
    std::string handleGetFriends(const std::vector<std::string>& args);
    std::string handleSendMessage(const std::vector<std::string>& args);
    std::string handleGetMessages(const std::vector<std::string>& args);
};

#endif // NETWORK_SERVICE_H