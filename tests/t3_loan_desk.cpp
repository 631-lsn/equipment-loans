#include "loan_desk.hpp"

#include <iostream>
#include <cassert>

int main() {
    LoanDesk d;
    d.addEquipment(std::unique_ptr<Equipment>(new Camera("C001", "Cam", 3)));
    assert(d.lend("C001", "张三", 4, 1) == -1);        // 库存不足
    assert(d.findById("C001")->available() == 3);      // 状态不变
    int id = d.lend("C001", "张三", 2, 1);
    assert(id == 1001);
    assert(d.totalLateFee(10) == 40.0);                // 逾期 2 天 × 20
    double fee = 0;
    assert(d.giveBack(id, 10, fee) && fee == 40.0);
    assert(!d.giveBack(id, 10, fee));                  // 重复归还被拒
    assert(d.findById("C001")->available() == 3);      // 库存恢复
    return 0;
}