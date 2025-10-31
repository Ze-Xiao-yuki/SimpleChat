//main.cpp
#include "NetworkService.h"
#include <iostream>

int main() {
    try {
        NetworkService server(8889, "chat.db");
        std::cout << "服务器启动成功 (最大连接数: 5)\n";
        std::cout << "按Q键停止服务器..." << std::endl;

        server.start();

        char input;
        while (std::cin >> input && toupper(input) != 'Q') {}

        server.stop();
    }
    catch (const std::exception& e) {
        std::cerr << "服务器错误: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}