#include "loan_desk.hpp"
#include "storage.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string readAll(const std::string& path) {
    std::ifstream in(path.c_str());
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str());
    out << content;
}

bool loadThrows(const std::string& path, std::string& msg) {
    try {
        Storage::load(path);
    } catch (const std::exception& e) {
        msg = e.what();
        return true;
    }
    return false;
}

} // namespace

int main() {
    const std::string out = "t4_save.txt";

    // ===== 1. 保存内容逐字核对 =====
    LoanDesk d;
    d.addEquipment(std::unique_ptr<Equipment>(new Camera("C001", "Canon R6", 5)));
    d.addEquipment(std::unique_ptr<Equipment>(new Laptop("L001", "ThinkPad X1", 4)));
    d.addEquipment(std::unique_ptr<Equipment>(new Projector("P001", "Epson EB-X06", 3)));
    assert(d.lend("C001", "张三", 2, 1) == 1001);
    assert(d.lend("L001", "李四", 1, 2) == 1002);
    double fee = 0;
    assert(d.giveBack(1002, 16, fee));

    Storage::save(d, out);
    const std::string expected =
        "V1\n"
        "E,Camera,C001,Canon R6,5,2\n"
        "E,Laptop,L001,ThinkPad X1,4,0\n"
        "E,Projector,P001,Epson EB-X06,3,0\n"
        "L,1001,C001,张三,2,1,8,-1\n"
        "L,1002,L001,李四,1,2,16,16\n";
    assert(readAll(out) == expected);
    std::cout << "[ok] save 格式正确\n";

    // ===== 2. 往返一致 =====
    LoanDesk r = Storage::load(out);
    assert(r.equipments().size() == 3);
    assert(r.loans().size() == 2);
    assert(r.findById("C001") != nullptr);
    assert(r.findById("C001")->typeTag() == "Camera");
    assert(r.findById("C001")->total() == 5);
    assert(r.findById("C001")->borrowed() == 2);
    assert(r.findById("C001")->available() == 3);
    assert(r.findById("L001")->typeTag() == "Laptop");
    assert(r.findById("L001")->borrowed() == 0);
    assert(r.findById("P001")->typeTag() == "Projector");
    const Loan* l1 = r.findLoan(1001);
    assert(l1 != nullptr && l1->borrower() == "张三" && l1->qty() == 2 &&
           l1->borrowDay() == 1 && l1->dueDay() == 8 && l1->returnedDay() == -1);
    const Loan* l2 = r.findLoan(1002);
    assert(l2 != nullptr && l2->borrower() == "李四" && l2->returnedDay() == 16);
    assert(r.lend("C001", "王五", 1, 5) == 1003);   // nextLoanId 恢复成 1003
    std::cout << "[ok] load 往返一致 + nextLoanId\n";

    // ===== 3. 坏文件：版本 / 空文件 / 不存在 =====
    std::string msg;
    writeFile("t4_bad.txt", "V2\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 版本错: " << msg << "\n";

    writeFile("t4_bad.txt", "");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 空文件: " << msg << "\n";

    assert(loadThrows("t4_no_such_file.txt", msg));
    std::cout << "[ok] 文件不存在: " << msg << "\n";

    // ===== 4. 坏行 =====
    writeFile("t4_bad.txt", "V1\nE,Camera,C001,R6,abc,2\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 非整数: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nE,Camera,C001,R6,5\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 字段数不够: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nX,foo\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 未知行类型: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nE,Phone,C001,R6,5,0\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 未知设备类别: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nE,Camera,C001,R6,5,7\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] borrowed > total: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nE,Camera,C001,R6,5,0\nE,Camera,C001,R6b,2,0\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 设备 ID 重复: " << msg << "\n";

    writeFile("t4_bad.txt", "V1\nL,1001,NOPE,张三,1,1,4,-1\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 借出单设备不存在: " << msg << "\n";

    writeFile("t4_bad.txt",
              "V1\nE,Camera,C001,R6,5,0\n"
              "L,1001,C001,张三,1,1,4,-1\nL,1001,C001,李四,1,1,4,-1\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 借出单号重复: " << msg << "\n";

    // 借出单字段非法（qty=0）：Loan 构造函数会抛 invalid_argument
    writeFile("t4_bad.txt", "V1\nE,Camera,C001,R6,5,1\nL,1001,C001,张三,0,1,8,-1\n");
    assert(loadThrows("t4_bad.txt", msg));
    std::cout << "[ok] 借出单 qty=0 被拒: " << msg << "\n";

    // ===== 5. CRLF + 空行容忍 =====
    writeFile("t4_crlf.txt",
              "V1\r\n"
              "\r\n"
              "E,Camera,C001,Canon R6,5,1\r\n"
              "L,1001,C001,张三,1,1,8,-1\r\n");
    LoanDesk c = Storage::load("t4_crlf.txt");
    assert(c.equipments().size() == 1);
    assert(c.loans().size() == 1);
    std::cout << "[ok] CRLF 与空行\n";

    // ===== 6. 保存失败路径 =====
    bool saveThrew = false;
    try {
        Storage::save(d, "missing-dir/out.txt");
    } catch (const std::exception& e) {
        saveThrew = true;
        std::cout << "[ok] 保存失败: " << e.what() << "\n";
    }
    assert(saveThrew);

    // 清理
    std::remove(out.c_str());
    std::remove("t4_bad.txt");
    std::remove("t4_crlf.txt");

    std::cout << "ALL TESTS PASSED\n";
    return 0;
}
