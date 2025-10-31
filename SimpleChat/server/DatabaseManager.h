//DatabaseManager.h
#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include "sqlite3.h"
#include <string>
#include <vector>
#include <utility>    // for std::pair

class DatabaseManager {
public:
    explicit DatabaseManager(const std::string& dbPath);
    ~DatabaseManager();

    int getUserId(const std::string& username) const;

    // 用户管理
    bool createUser(const std::vector<std::string>& userData);
    bool validateUser(const std::string& username, const std::string& password);
    bool updateUser(int userId, const std::vector<std::string>& newData);
    std::vector<std::string> getUserInfo(int userId);

    // 好友管理
    bool addFriend(int user1, int user2);
    bool isFriend(int user1, int user2);
    std::vector<int> getFriendList(int userId);
    std::string getUsername(int userId);

    // 消息管理
    bool saveMessage(int sender, int receiver, const std::string& content);
    std::vector<std::vector<std::string>> getMessages(int user1, int user2);

    // 好友申请管理
    bool createRequest(int fromUser, const std::string& toUsername);
    bool processRequest(int requestId, int responderId, bool accept);
    std::vector<std::pair<int, std::string>> getPendingRequests(int userId);
    bool hasPendingRequest(int fromUser, int toUser);

private:
    sqlite3* db_;

    bool executeSQL(const std::string& sql);
    bool executeSQL(const std::string& sql, const std::vector<std::string>& params);
};

#endif // DATABASE_MANAGER_H