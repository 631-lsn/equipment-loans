#pragma once

#include <string>

class LoanDesk;

class Storage {
public:
    static void save(const LoanDesk& desk, const std::string& path);
    // 失败时抛 std::runtime_error（消息带行号），调用方的内存数据保持不变
    static LoanDesk load(const std::string& path);
};

//ai use
//static 成员函数，直接 Storage::save(...) 调用，不用创建 Storage 对象；