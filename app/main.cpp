#include <iostream>
#include <cstddef>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "equipment.hpp"
#include "loan_desk.hpp"
#include "storage.hpp"

using namespace std;

namespace{

const char* const kDefaultPath = "data/loans.txt";
//print menu
void printMenu() {
    cout << "\n========== 设备借还柜台 ==========\n"
         << " 1. 添加设备\n"
         << " 2. 查询（按设备 / 按借用人）\n"
         << " 3. 统计报表\n"
         << " 4. 借出\n"
         << " 5. 归还\n"
         << " 6. 保存 / 载入\n"
         << " 0. 退出（自动保存）\n"
         << "==================================\n";
}
//统一用getline读输入
bool readLine(const string& prompt, string& out) {
    cout << prompt;
    if (!getline(cin, out)) return false;
    return true;
}
//把一整行文本严格解析成 int
bool parseInt(const string& line, int& value) {
    istringstream iss(line);
    int v = 0;
    char extra = '\0';
    if (!(iss >> v)) return false;
    if (iss >> extra) return false;
    value = v;
    return true;
}
// 询问"今天是第 N 天"，直接回车沿用上次的值；返回 false 表示本次操作中止（EOF 或输入非法）。
bool askToday(int& today) {
    cout << "今天是第N天（回车沿用第 " << today << " 天）：";
    string line;
    if (!getline(cin, line)) return false;
    if (line.empty()) return true;
    int v = 0;
    if (!parseInt(line, v) || v < 1) {
        cout << "错误：天数必须是正整数（操作未生效）\n";
        return false;
    }
    today = v;
    return true;
}

// 打印一台设备的一行信息
void printEquipmentLine(const Equipment& eq) {
    cout << left << setw(8) << eq.id()
         << setw(10) << eq.typeTag()
         << setw(20) << eq.name()
         << "总 " << eq.total()
         << " / 已借 " << eq.borrowed()
         << " / 可借 " << eq.available()
         << "，借期 " << eq.maxLoanDays() << " 天"
         << "，滞纳金 " << eq.lateFeePerDay() << " 元/天\n";
}

// 打印一张借出单的一行信息
void printLoanLine(const Loan& loan, const LoanDesk& desk, int today) {
    const Equipment* eq = desk.findById(loan.equipId());
    cout << "单号 " << loan.loanId() << "  " << loan.equipId() << ' ';
    if (eq != nullptr) cout << eq->name();
    cout << "  ×" << loan.qty()
         << "  借出第 " << loan.borrowDay() << " 天"
         << "  到期第 " << loan.dueDay() << " 天"
         << "  归还: ";
    if (loan.isReturned()) cout << "第 " << loan.returnedDay() << " 天";
    else cout << "未还";
    if (loan.isOverdue(today)) {
        const double fee = (eq != nullptr) ? loan.lateFee(today, eq->lateFeePerDay()) : 0.0;
        cout << "  逾期 " << loan.overdueDays(today) << " 天，滞纳金 " << fee << " 元";
    }
    cout << '\n';
}
// 调用 Storage::save 把当前台账保存到 path，并打印结果
// 菜单保存和退出自动保存；保存失败时提示错误且原存档保持不变
void saveTo(const LoanDesk& desk, const string& path) {
    try {
        Storage::save(desk, path);
        cout << "已保存：设备 " << desk.equipments().size() << " 个、借出单 "
             << desk.loans().size() << " 条 → " << path << '\n';
    } catch (const exception& e) {
        cout << "错误：" << e.what() << "（原存档保持不变）\n";
    }
} //save外面又接try，报错接到最外面的catch



// ---------- 1. 添加设备 ----------
void flowAddEquipment(LoanDesk& desk) {
    string typeLine, id, name, totalLine;
    if (!readLine("类别（1 相机 / 2 笔记本 / 3 投影仪）: ", typeLine)) return;
    if (!readLine("设备 ID: ", id)) return;
    if (!readLine("名称: ", name)) return;
    if (!readLine("初始库存: ", totalLine)) return;

    int total = 0;
    if (!parseInt(totalLine, total)) {
        cout << "错误：库存必须是整数（操作未生效）\n";
        return;
    }
    if (desk.findById(id) != nullptr) {
        cout << "错误：设备 ID 已存在（操作未生效）\n";
        return;
    }

    unique_ptr<Equipment> eq;
    try {
        if (typeLine == "1") eq.reset(new Camera(id, name, total));
        else if (typeLine == "2") eq.reset(new Laptop(id, name, total));
        else if (typeLine == "3") eq.reset(new Projector(id, name, total));
        else {
            cout << "错误：类别必须是 1/2/3（操作未生效）\n";
            return;
        }
    } catch (const invalid_argument& e) {
        cout << "错误：" << e.what() << "（操作未生效）\n";
        return;
    }

    cout << "已添加：" << eq->typeTag() << ' ' << eq->id() << " \"" << eq->name()
         << "\"，库存 " << eq->total() << '\n';
    desk.addEquipment(std::move(eq));   // ID 已查重，这里必然成功
}

// ---------- 2a. 查询设备 ----------
void flowSearchEquipment(const LoanDesk& desk) {
    string keyword;
    if (!readLine("输入设备 ID 或名称关键词（直接回车列出全部）: ", keyword)) return;

    vector<const Equipment*> hits;
    if (keyword.empty()) {
        for (std::size_t i = 0; i < desk.equipments().size(); ++i) {
            hits.push_back(desk.equipments()[i].get());
        }
    } else {
        const Equipment* exact = desk.findById(keyword);
        if (exact != nullptr) hits.push_back(exact);
        else hits = desk.searchByName(keyword);
    }

    if (hits.empty()) {
        cout << "未找到匹配设备\n";
        return;
    }
    for (std::size_t i = 0; i < hits.size(); ++i) printEquipmentLine(*hits[i]);
}

// ---------- 2b. 按借用人查询 ----------
void flowSearchByBorrower(const LoanDesk& desk, int today) {
    string who;
    if (!readLine("借用人姓名: ", who)) return;

    const vector<const Loan*> list = desk.loansOf(who);
    if (list.empty()) {
        cout << "该借用人暂无借还记录\n";
        return;
    }
    cout << "（按今天第 " << today << " 天计算逾期）\n";
    for (std::size_t i = 0; i < list.size(); ++i) printLoanLine(*list[i], desk, today);
}
// 菜单 2：查询子菜单，分派到"按设备"或"按借用人"
void flowSearch(const LoanDesk& desk, int today) {
    string sub;
    if (!readLine("a. 按设备   b. 按借用人 : ", sub)) return;
    if (sub == "a" || sub == "A") flowSearchEquipment(desk);
    else if (sub == "b" || sub == "B") flowSearchByBorrower(desk, today);
    else cout << "错误：未知子选项（操作未生效）\n";
}

// ---------- 3. 统计报表 ----------
//询问 today → 打印库存总览、逾期清单、滞纳金合计、可借为 0 的设备。
void flowStatistics(const LoanDesk& desk, int& today) {
    if (!askToday(today)) return;

    int totalStock = 0, borrowedCount = 0, availableCount = 0;
    for (std::size_t i = 0; i < desk.equipments().size(); ++i) {
        const Equipment& eq = *desk.equipments()[i];
        totalStock += eq.total();
        borrowedCount += eq.borrowed();
        availableCount += eq.available();
    }
    cout << "设备 " << desk.equipments().size() << " 条，总库存 " << totalStock
         << "，已借出 " << borrowedCount << "，可借 " << availableCount << '\n';

    const vector<const Loan*> overdue = desk.overdueList(today);
    if (overdue.empty()) {
        cout << "（无逾期记录）\n";
    } else {
        cout << "逾期清单：\n";
        for (std::size_t i = 0; i < overdue.size(); ++i) {
            const Loan& loan = *overdue[i];
            const Equipment* eq = desk.findById(loan.equipId());
            const double fee = (eq != nullptr) ? loan.lateFee(today, eq->lateFeePerDay()) : 0.0;
            cout << "  单号 " << loan.loanId() << "  " << loan.borrower()
                 << "  " << loan.equipId() << "  逾期 " << loan.overdueDays(today)
                 << " 天  滞纳金 " << fee << " 元\n";
        }
    }
    cout << "滞纳金合计：" << desk.totalLateFee(today) << " 元\n";

    vector<string> emptyIds;
    for (std::size_t i = 0; i < desk.equipments().size(); ++i) {
        const Equipment& eq = *desk.equipments()[i];
        if (eq.available() == 0) emptyIds.push_back(eq.id());
    }
    if (!emptyIds.empty()) {
        cout << "需补货（可借为 0）：";
        for (std::size_t i = 0; i < emptyIds.size(); ++i) {
            if (i > 0) cout << ' ';
            cout << emptyIds[i];
        }
        cout << '\n';
    }
}

// ---------- 4. 借出 ----------
//询问 today、设备 ID、借用人、数量 → 校验 → 调 LoanDesk::lend → 打印单号与到期日。
void flowLend(LoanDesk& desk, int& today) {
    if (!askToday(today)) return;
    string id, who, qtyLine;
    if (!readLine("设备 ID: ", id)) return;
    if (!readLine("借用人姓名: ", who)) return;
    if (!readLine("数量: ", qtyLine)) return;

    int qty = 0;
    if (!parseInt(qtyLine, qty)) {
        cout << "错误：数量必须是整数（操作未生效）\n";
        return;
    }
    const Equipment* eq = desk.findById(id);
    if (eq == nullptr) {
        cout << "错误：设备不存在（操作未生效）\n";
        return;
    }
    if (qty < 1 || qty > 99) {
        cout << "错误：数量必须在 1..99 之间（操作未生效）\n";
        return;
    }
    if (who.empty() || who.size() > 20 || who.find(',') != string::npos) {
        cout << "错误：借用人姓名必须为 1..20 个字符且不含半角逗号（操作未生效）\n";
        return;
    }
    if (qty > eq->available()) {
        cout << "错误：库存不足（可借 " << eq->available() << "，操作未生效）\n";
        return;
    }

    const int loanId = desk.lend(id, who, qty, today);
    if (loanId < 0) {
        cout << "错误：借出失败（操作未生效）\n";
        return;
    }
    cout << "借出成功：单号 " << loanId << "，" << eq->typeTag() << ' ' << eq->id()
         << " ×" << qty << "，第 " << today << " 天借出，第 "
         << today + eq->maxLoanDays() << " 天到期\n";
}

// ---------- 5. 归还 ----------
//询问 today、借出单号 → 检查单存在且未还 → 调 LoanDesk::giveBack → 打印是否逾期及滞纳金。
void flowGiveBack(LoanDesk& desk, int& today) {
    if(!askToday(today)) return;
    string idLine;
    if (!readLine("借出单号：", idLine)) return;
    int loanId = 0;
    if (!parseInt(idLine, loanId)) {
        cout << "错误：单号必须是整数（操作未生效）\n";
        return;
    }
    const Loan* loan = desk.findLoan(loanId);
    if (loan == nullptr) {
        cout << "错误：借出单不存在（操作未生效）\n";
        return;
    }
    if (loan->isReturned()) {
        cout << "错误：该单已归还（操作未生效）\n";
        return;
    }

    const int days = loan->overdueDays(today);
    double fee = 0.0;
    if (!desk.giveBack(loanId, today, fee)) {
        cout << "错误：归还失败（操作未生效）\n";
        return;
    }
    if (days > 0) {
        cout << "归还成功：单号 " << loanId << "，逾期 " << days
             << " 天，滞纳金 " << fee << " 元\n";
    } else {
        cout << "归还成功：单号 " << loanId << "（按期归还）\n";
    }
}

// ---------- 6. 保存 / 载入 ----------
//子选项 a 保存到默认存档；b 输入路径（回车用默认）载入
void flowSaveLoad(LoanDesk& desk) {
    string sub;
    if (!readLine("a. 保存   b. 载入 : ", sub)) return;
    if (sub == "a" || sub == "A") {
        saveTo(desk, kDefaultPath);
        return;
    }
    if (sub != "b" && sub != "B") {
        cout << "错误：未知子选项（操作未生效）\n";
        return;
    }

    string path;
    if (!readLine(string("存档路径（回车用 ") + kDefaultPath + "）: ", path)) return;
    if (path.empty()) path = kDefaultPath;

    try {
        LoanDesk loaded = Storage::load(path);   // 整份成功才替换
        desk = std::move(loaded);
        cout << "已载入：设备 " << desk.equipments().size() << " 条，借出单 "
             << desk.loans().size() << " 条\n";
    } catch (const exception& e) {
        cout << "错误：" << e.what() << "（操作未生效）\n";
    }
}

} //namespace


//------------程序入口-----------------
//启动时尝试载入默认存档 → 循环显示菜单并按选项分派到 flowXxx →
//退出（0 或 EOF）时自动保存到默认路径。
//目的：把 6 个用户操作串成一个工作流；任何异常都转成友好提示，不崩溃。
int main() {
    LoanDesk desk;
    try {
        desk = Storage::load(kDefaultPath);
        cout << "已载入：设备" << desk.equipments().size() << " 个，借出单 "
             << desk.loans().size() << " 条\n";
    } catch (const exception& e) {
        cout << "（未载入存档：" << e.what() << "）\n";
        cout << "（以空库启动，退出时自动保存到 " << kDefaultPath << "）\n";
    }

    int today = 1;
    bool running = true;
    while (running) {
        printMenu();
        cout << "选择：";
        string choice;
        if (!getline(cin, choice)) break;  //Ctrl+D / Ctrl+Z -> 安全退出

        if (choice == "1") flowAddEquipment(desk);
        else if (choice == "2") flowSearch(desk, today);
        else if (choice == "3") flowStatistics(desk, today);
        else if (choice == "4") flowLend(desk, today);
        else if (choice == "5") flowGiveBack(desk, today);
        else if (choice == "6") flowSaveLoad(desk);
        else if (choice == "0") running = false;
        else cout << "错误：未知选项（操作未生效）\n";
    }

    saveTo(desk, kDefaultPath);
    cout << "再见。\n";
    return 0;
}


//ai use
//理清每一个包装的结构嵌套思路（在整个程序开始写之前已与ai商讨完毕）
