//ProtocolDefs.h
#ifndef PROTOCOL_DEFS_H
#define PROTOCOL_DEFS_H

#include <string>

#define DELIMITER '|'

namespace Response {
    const std::string SUCCESS = "SUCCESS";
    const std::string FAILED = "FAILED";
    const std::string CONNECT_OK = "CONNECT_OK";
    const std::string CONNECT_FAIL = "CONNECT_FAIL";
    const std::string REQUEST_NOT_FOUND = "REQUEST_NOT_FOUND";
    const std::string ALREADY_FRIENDS = "ALREADY_FRIENDS";
    const std::string NOT_FRIENDS = "NOT_FRIENDS";
    const std::string MESSAGE_TOO_LONG = "MESSAGE_TOO_LONG";
    const std::string INVALID_RECEIVER = "INVALID_RECEIVER";
    const std::string NO_MESSAGES = "NO_MESSAGES";
}

namespace Command {
    const std::string CONNECT = "CONNECT";
    const std::string LOGIN = "LOGIN";
    const std::string REGISTER = "REGISTER";
    const std::string UPDATE_PROFILE = "UPDATE_PROFILE";
    const std::string SEND_MESSAGE = "SEND_MESSAGE";
    const std::string ADD_FRIEND = "ADD_FRIEND";
    const std::string RESPOND_REQUEST = "RESPOND_REQUEST";
    const std::string GET_FRIENDS = "GET_FRIENDS";
    const std::string GET_MESSAGES = "GET_MESSAGES";
    const std::string GET_REQUESTS = "GET_REQUESTS";
    const std::string GET_USERINFO = "GET_USERINFO";
}

#endif // PROTOCOL_DEFS_H