//DatabaseManager.cpp
#include "DatabaseManager.h"
#include "ProtocolDefs.h"
#include <iostream>
#include <algorithm>

// 构造函数：打开数据库并创建表
DatabaseManager::DatabaseManager(const std::string& dbPath) : db_(nullptr) {
    if (sqlite3_open(dbPath.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "无法打开数据库: " << sqlite3_errmsg(db_) << std::endl;
        throw std::runtime_error("Database open failed");
    }

    const char* createTablesSQL =
        // 用户表
        "CREATE TABLE IF NOT EXISTS users ("
        "userid INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT UNIQUE NOT NULL,"
        "password TEXT NOT NULL,"
        "gender TEXT,"
        "age INTEGER,"
        "zodiac TEXT,"
        "hobbies TEXT);"

        // 好友关系表
        "CREATE TABLE IF NOT EXISTS friends ("
        "userid INTEGER,"
        "friendid INTEGER,"
        "PRIMARY KEY (userid, friendid),"
        "FOREIGN KEY (userid) REFERENCES users(userid),"
        "FOREIGN KEY (friendid) REFERENCES users(userid));"

        // 消息表
        "CREATE TABLE IF NOT EXISTS messages ("
        "messageid INTEGER PRIMARY KEY AUTOINCREMENT,"
        "sender INTEGER NOT NULL,"
        "receiver INTEGER NOT NULL,"
        "content TEXT NOT NULL,"
        "send_time DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY (sender) REFERENCES users(userid),"
        "FOREIGN KEY (receiver) REFERENCES users(userid));"

        // 好友申请表
        "CREATE TABLE IF NOT EXISTS friend_requests ("
        "requestid INTEGER PRIMARY KEY AUTOINCREMENT,"
        "from_user INTEGER NOT NULL,"
        "to_user INTEGER NOT NULL,"
        "request_time DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY (from_user) REFERENCES users(userid),"
        "FOREIGN KEY (to_user) REFERENCES users(userid));";

    if (!executeSQL(createTablesSQL)) {
        throw std::runtime_error("Failed to create tables");
    }
}

// 析构函数：关闭数据库
DatabaseManager::~DatabaseManager() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

// 创建用户
bool DatabaseManager::createUser(const std::vector<std::string>& userData) {
    if (userData.size() != 6) { // 必须6个参数
        std::cerr << "注册参数数量错误" << std::endl;
        return false;
    }

    const std::string sql =
        "INSERT INTO users (username, password, gender, age, zodiac, hobbies) "
        "VALUES (?, ?, ?, ?, ?, ?)";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "SQL准备失败: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }

    // 参数绑定（索引从1开始）
    for (int i = 0; i < 6; ++i) {
        sqlite3_bind_text(stmt, i + 1, userData[i].c_str(), -1, SQLITE_STATIC);
    }

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);

    if (!success) {
        std::cerr << "注册失败: " << sqlite3_errmsg(db_) << std::endl;
    }
    return success;
}

// 验证用户登录
bool DatabaseManager::validateUser(const std::string& username, const std::string& password) {
    const std::string sql =
        "SELECT userid FROM users WHERE username = ? AND password = ?";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_STATIC);

    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return exists;
}



// 更新用户信息
bool DatabaseManager::updateUser(int userId, const std::vector<std::string>& newData) {
    if (newData.size() != 6) return false;

    const std::string sql =
        "UPDATE users SET username = ?, password = ?, gender = ?, "
        "age = ?, zodiac = ?, hobbies = ? WHERE userid = ?";

    std::vector<std::string> params = newData;
    params.push_back(std::to_string(userId));

    return executeSQL(sql, params);
}

// 获取用户信息
std::vector<std::string> DatabaseManager::getUserInfo(int userId) {
    const std::string sql =
        "SELECT username, password, gender, age, zodiac, hobbies "
        "FROM users WHERE userid = ?";

    sqlite3_stmt* stmt;
    std::vector<std::string> result;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return result;
    }

    sqlite3_bind_int(stmt, 1, userId);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        for (int i = 0; i < 6; i++) {
            const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, i));
            result.emplace_back(text ? text : "");
        }
    }

    sqlite3_finalize(stmt);
    return result;
}

// 验证好友关系
bool DatabaseManager::isFriend(int user1, int user2) {
    const std::string sql =
        "SELECT 1 FROM friends WHERE userid = ? AND friendid = ? LIMIT 1";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, user1);
    sqlite3_bind_int(stmt, 2, user2);

    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return exists;
}

// 添加好友关系
bool DatabaseManager::addFriend(int user1, int user2) {
    const std::string sql =
        "INSERT OR IGNORE INTO friends (userid, friendid) VALUES (?, ?)";

    std::vector<std::string> params = {
        std::to_string(user1),
        std::to_string(user2)
    };

    return executeSQL(sql, params);
}

// 获取好友列表
std::vector<int> DatabaseManager::getFriendList(int userId) {
    const std::string sql =
        "SELECT friendid FROM friends WHERE userid = ?";

    sqlite3_stmt* stmt;
    std::vector<int> friends;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return friends;
    }

    sqlite3_bind_int(stmt, 1, userId);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        friends.push_back(sqlite3_column_int(stmt, 0));
    }

    sqlite3_finalize(stmt);
    return friends;
}

// 保存消息
bool DatabaseManager::saveMessage(int sender, int receiver, const std::string& content) {
    const std::string sql =
        "INSERT INTO messages (sender, receiver, content) VALUES (?, ?, ?)";

    std::vector<std::string> params = {
        std::to_string(sender),
        std::to_string(receiver),
        content
    };

    return executeSQL(sql, params);
}

// 获取两人聊天记录
std::vector<std::vector<std::string>> DatabaseManager::getMessages(int user1, int user2) {
    const std::string sql =
        "SELECT "
        "sender, "
        "content, "
        "strftime('%Y-%m-%d %H:%M', send_time) as formatted_time "  // 格式化时间
        "FROM messages "
        "WHERE (sender = ? AND receiver = ?) OR (sender = ? AND receiver = ?) "
        "ORDER BY send_time";  // 按时间排序

    sqlite3_stmt* stmt;
    std::vector<std::vector<std::string>> messages;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "消息查询失败: " << sqlite3_errmsg(db_) << std::endl;
        return messages;
    }

    // 绑定参数
    sqlite3_bind_int(stmt, 1, user1);
    sqlite3_bind_int(stmt, 2, user2);
    sqlite3_bind_int(stmt, 3, user2);
    sqlite3_bind_int(stmt, 4, user1);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        std::vector<std::string> message;
        // 0:sender, 1:content, 2:formatted_time
        message.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
        message.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        message.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        messages.push_back(message);
    }

    sqlite3_finalize(stmt);
    return messages;
}

// 创建好友申请
bool DatabaseManager::createRequest(int fromUser, const std::string& toUsername) {
    int toUserId = getUserId(toUsername);
    if (toUserId == -1 || fromUser == toUserId) {
        return false;
    }

    // 检查是否已是好友
    if (isFriend(fromUser, toUserId)) {
        return false;
    }

    // 检查是否已有未处理的请求
    if (hasPendingRequest(fromUser, toUserId)) {
        return false;
    }

    const std::string sql =
        "INSERT INTO friend_requests (from_user, to_user) VALUES (?, ?)";

    std::vector<std::string> params = {
        std::to_string(fromUser),
        std::to_string(toUserId)
    };

    return executeSQL(sql, params);
}

//检查是否有未处理的请求
bool DatabaseManager::hasPendingRequest(int fromUser, int toUser) {
    const std::string sql =
        "SELECT 1 FROM friend_requests WHERE from_user = ? AND to_user = ? LIMIT 1";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, fromUser);
    sqlite3_bind_int(stmt, 2, toUser);

    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return exists;
}

// 处理好友申请
bool DatabaseManager::processRequest(int fromUserId, int responderId, bool accept) {
    // 开始事务
    executeSQL("BEGIN TRANSACTION");

    // 查询请求是否存在（检查 from_user 和 to_user 是否匹配）
    const std::string checkSql =
        "SELECT requestid FROM friend_requests "
        "WHERE from_user = ? AND to_user = ?";  // 关键修改：按 from_user 和 to_user 查询

    sqlite3_stmt* stmt;
    int requestId = -1;

    if (sqlite3_prepare_v2(db_, checkSql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        executeSQL("ROLLBACK");
        return false;
    }

    // 绑定参数：from_user 和 to_user（当前用户）
    sqlite3_bind_int(stmt, 1, fromUserId);
    sqlite3_bind_int(stmt, 2, responderId);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        requestId = sqlite3_column_int(stmt, 0);  // 获取 requestid
    }
    sqlite3_finalize(stmt);

    if (requestId == -1) {
        executeSQL("ROLLBACK");
        return false;
    }

    // 删除申请（保持不变）
    const std::string deleteSql = "DELETE FROM friend_requests WHERE requestid = ?";
    if (!executeSQL(deleteSql, { std::to_string(requestId) })) {
        executeSQL("ROLLBACK");
        return false;
    }

    // 接受请求时建立双向好友关系（保持不变）
    if (accept) {
        if (!addFriend(fromUserId, responderId) || !addFriend(responderId, fromUserId)) {
            executeSQL("ROLLBACK");
            return false;
        }
    }

    executeSQL("COMMIT");
    return true;
}

// 获取待处理申请
std::vector<std::pair<int, std::string>> DatabaseManager::getPendingRequests(int userId) {
    const std::string sql =
        "SELECT from_user FROM friend_requests WHERE to_user = ? "
        "ORDER BY request_time";

    sqlite3_stmt* stmt;
    std::vector<std::pair<int, std::string>> requests;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return requests;
    }

    sqlite3_bind_int(stmt, 1, userId);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int fromUserId = sqlite3_column_int(stmt, 0);
        std::string username = getUsername(fromUserId);
        if (!username.empty()) {
            requests.emplace_back(fromUserId, username);
        }
    }

    sqlite3_finalize(stmt);
    return requests;
}

// 执行SQL语句（无参数）
bool DatabaseManager::executeSQL(const std::string& sql) {
    char* errMsg = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "SQL error: " << (errMsg ? errMsg : "unknown") << std::endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

// 执行带参数的SQL语句
bool DatabaseManager::executeSQL(const std::string& sql, const std::vector<std::string>& params) {
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Prepare failed: " << sqlite3_errmsg(db_) << std::endl;
        return false;
    }

    for (int i = 0; i < params.size(); i++) {
        sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_STATIC);
    }

    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    if (!success) {
        std::cerr << "Execution failed: " << sqlite3_errmsg(db_) << std::endl;
    }

    sqlite3_finalize(stmt);
    return success;
}

// 根据用户名获取用户ID
int DatabaseManager::getUserId(const std::string& username) const {  // 添加 const
    const std::string sql = "SELECT userid FROM users WHERE username = ?";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return -1;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_STATIC);
    int userId = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int(stmt, 0) : -1;
    sqlite3_finalize(stmt);

    return userId;
}

// 根据用户ID获取用户名
std::string DatabaseManager::getUsername(int userId) {
    const std::string sql = "SELECT username FROM users WHERE userid = ?";

    sqlite3_stmt* stmt;
    std::string username;

    if (sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return "";
    }

    sqlite3_bind_int(stmt, 1, userId);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char* text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        if (text) username = text;
    }

    sqlite3_finalize(stmt);
    return username;
}