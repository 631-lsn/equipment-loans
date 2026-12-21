#include "equipment.hpp"

#include <cctype>
#include <stdexcept>

using namespace std;

namespace {
bool hasWhitespace(const string& s) {
    for (string::size_type i = 0; i<s.size(); ++i) {
        if (isspace(static_cast<unsigned char>(s[i])) != 0) return true;
    }
    return false;
}
}//匿名命名空间、s.size() 的返回类型就是 string::size_type、isspace要求参数无符号所以要static_cast<类型>(值)进行转换

Equipment::Equipment(const string& id, const string& name, int total)
    : id_(id), name_(name), total_(total), borrowed_(0) {
        //异常值
        if (id_.empty()) throw invalid_argument("设备id不能为空");
        if (hasWhitespace(id_)) throw invalid_argument("设备id不能包含空白字符");
        if (name_.empty()) throw invalid_argument("设备名称不能为空");
        if (name_.size() > 30) throw invalid_argument("设备名称不能过长");
        if (name_.find(',') != string::npos) throw invalid_argument("设备名称不能包含半角逗号（存档格式限制）");
        if (total_ < 1) throw invalid_argument("库存数必须大于等于1");
    }
Equipment::~Equipment() {}

bool Equipment::borrow(int qty) {
    if (qty > available() || qty < 1) return false;
    borrowed_ += qty;
    return true;
}
bool Equipment::giveBack(int qty) {
    if (qty > borrowed_ || qty < 1) return false;
    borrowed_ -= qty;
    return true;
}
bool Equipment::restoreBorrowed(int n) {
    if (n < 0 || n > total_) return false;
    borrowed_ = n;
    return true;
}

//ai use:
//1.用匿名命名空间
//2.提醒isspace范围
//3.用<stdexcept>报错
//4.提醒hasWhitespace错误输入类型
//5.通过main.cpp测试


