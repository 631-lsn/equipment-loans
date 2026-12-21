#include "storage.hpp"

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "loan_desk.hpp"

using namespace std;

namespace {
//拆分字符串
vector<string> splitFeilds(const string& line) {
    vector<string> out;
    string cur;
    for (string::size_type i = 0; i < line.size(); ++i) {
        if (line[i] == ',') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += line[i];
        }
    }
    out.push_back(cur);
    return out;
}
//严格字符串转整数型
int parseIntStrict(const string& s) {
    istringstream iss(s); //把s变成流
    int v = 0;
    char extra = '\0';
    if (!(iss>>v) || (iss >> extra)) {
        throw runtime_error("不是整数：'" + s + "'");
    }
    return v;
}
//用输出流拼带行号的错误信息，方便定位问题
string numbered(int lineNo, const string& msg) {
    ostringstream oss;
    oss << "第 " << lineNo << " 行：" << msg;
    return oss.str(); 
}
} //namespace

// 把整个 LoanDesk（全部设备 + 全部借出单）保存为文本存档 v1（存档版本标准）。
// 格式：首行 "V1"；每台设备一行 E,type,id,name,total,borrowed；
//       每张借出单一行 L,loanId,equipId,borrower,qty,borrowDay,dueDay,returnedDay。
// 流程：先写临时文件 <path>.tmp → 确认写成功 → 删旧档 → rename 替换成 path。
// 目的：保证写到一半失败时不会损坏已有存档；任何 I/O 失败抛 std::runtime_error。

void Storage::save(const LoanDesk& desk, const string& path) {
    const string tmp = path+".tmp"; //构造临时文件名
    ofstream out(tmp.c_str(), ios::out | ios::trunc);
    if (!out) throw runtime_error("无法写入临时文件：" + tmp); // 为真说明：文件没打开成功（目录不存在/没权限/路径非法）

    out << "V1\n";
    //设备记录
    for (size_t i = 0; i < desk.equipments().size(); ++i) {
        const Equipment& eq = *desk.equipments()[i];
        out << "E," << eq.typeTag() << ',' << eq.id() << ',' << eq.name()
            << ',' << eq.total() << ',' << eq.borrowed() << '\n';
    }
    //借出记录
    for (size_t i = 0; i < desk.loans().size(); ++i) {
        const Loan& loan = desk.loans()[i];
        out << "L," << loan.loanId() << ',' << loan.equipId() << ','
            << loan.borrower() << ',' << loan.qty() << ',' << loan.borrowDay()
            << ',' << loan.dueDay() << ',' << loan.returnedDay() << '\n';
    }

    out.flush(); //出缓冲区
    if(!out) {
        out.close();
        remove(tmp.c_str());
        throw std::runtime_error("写入存档失败: " + tmp);
    } // 为真说明：写的过程中出错了（磁盘满、写不进去）
    out.close();

    // 先删旧档再改名：Windows 上 rename 不能覆盖已存在的文件
    remove(path.c_str());
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        remove(tmp.c_str());
        throw runtime_error("无法替代存档文件："+ path);
    }

}

// 从文本存档 v1 读出一个完整的 LoanDesk（设备 + 借出单）。
// 流程：校验首行 V1 → 逐行拆字段 → E 行按类别标签用工厂重建 Camera/Laptop/Projector
//       （并 restoreBorrowed 恢复已借出数）→ L 行重建 Loan 并挂到对应设备上。
// 规则：任何一行非法（字段数不对、非整数、未知类别、ID/单号重复、数值越界…）
//       都抛 std::runtime_error（消息带行号）；结果先建在局部 desk 里，
//       全部成功才返回，所以调用方原有数据不受影响（整份拒绝）。
LoanDesk Storage::load(const string& path) {
    ifstream in(path.c_str()); //打开对应文件，准备读取
    if (!in) throw runtime_error("无法打开存档文件："+path);

    string line;
    if (!getline(in, line)) throw runtime_error("存档为空（缺少版本行）");
    if (!line.empty() && line[line.size()-1]=='\r') line.erase(line.size()-1); //windows文件行尾\r\n
    if (line != "V1") throw runtime_error("第1行：版本应为V1，实际为‘"+ line + "’");

    // 先只把文字解析成"原始记录"，整份解析成功后再统一建对象。
    struct EquipRec {          // E 行的一条原始记录（还没建 Equipment 对象）
        int lineNo;
        std::string type;
        std::string id;
        std::string name;
        int total;
        int borrowed;
    };
    struct LoanRec {           // L 行的一条原始记录（还没建 Loan 对象）
        int lineNo;
        int loanId;
        std::string equipId;
        std::string borrower;
        int qty;
        int borrowDay;
        int dueDay;
        int returnedDay;
    };

    vector<EquipRec> equipRecs;
    vector<LoanRec> loanRecs;

    int lineNo = 1;
    while (getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line[line.size()-1] == '\r') line.erase(line.size()-1);
        if (line.empty()) continue;

        const vector<string> f = splitFeilds(line);
        try {
            if (f[0] == "E") {
                if (f.size() != 6) throw runtime_error("E行应有 6 个字段（E,type,id,name,total,borrowed）");
                EquipRec r;
                r.lineNo = lineNo;
                r.type = f[1];
                r.id = f[2];
                r.name = f[3];
                r.total = parseIntStrict(f[4]);
                r.borrowed = parseIntStrict(f[5]);
                equipRecs.push_back(r);
            } else if (f[0] == "L") {
                if (f.size() != 8) throw runtime_error("L 行应有 8 个字段（L,loanId,equipId,borrower,qty,borrowDay,dueDay,returnedDay）");
                LoanRec r;
                r.lineNo = lineNo;
                r.loanId = parseIntStrict(f[1]);
                r.equipId = f[2];
                r.borrower = f[3];
                r.qty = parseIntStrict(f[4]);
                r.borrowDay = parseIntStrict(f[5]);
                r.dueDay = parseIntStrict(f[6]);
                r.returnedDay = parseIntStrict(f[7]);
                loanRecs.push_back(r);
            } else {
                throw runtime_error("未知行类型‘"+ f[0]+ "’ （应为 E 或 L）");
            }
        } catch (const exception& e) {
            throw runtime_error(numbered(lineNo, e.what())); //给出错误行
        }
    }

    // 先建全部设备，再挂借出单（与行顺序无关）
    LoanDesk desk;
    for (size_t i = 0; i<equipRecs.size(); ++i) {
        const EquipRec& r = equipRecs[i];
        unique_ptr<Equipment> eq;
        try {
            if (r.type == "Camera") {
                eq.reset(new Camera(r.id, r.name, r.total)); //把智能指针改指另一个方向
            } else if (r.type == "Laptop") {
                eq.reset(new Laptop(r.id, r.name, r.total));
            } else if (r.type == "Projector") {
                eq.reset(new Projector(r.id, r.name, r.total));
            } else {
                throw std::runtime_error(numbered(r.lineNo, "未知设备类别 '" + r.type + "'"));
            }
            if (!eq->restoreBorrowed(r.borrowed)) {
                throw runtime_error(numbered(r.lineNo, "已借出数必须在 0..total 之间"));
            }
        } catch (const invalid_argument& e) {
            throw runtime_error(numbered(r.lineNo, e.what())); //构造函数检验出错等其他问题
        }
        if (!desk.addEquipment(std::move(eq))) {
            throw runtime_error(numbered(r.lineNo, "设备 ID 重复: " + r.id));
        }
    }

    for (size_t i = 0; i < loanRecs.size(); ++i) {
        const LoanRec& r = loanRecs[i];
        try {
            Loan loan(r.loanId, r.equipId, r.borrower, r.qty, r.borrowDay, r.dueDay, r.returnedDay);
            if (!desk.addLoan(loan)) {
                throw runtime_error(numbered(r.lineNo, "借出单号重复或设备不存在"));
            }
        } catch (const invalid_argument& e) {
            throw runtime_error(numbered(r.lineNo, e.what()));
        }
    }

    return desk;
}

// ai use
//读写文件部分全由ai指导
//istringstream ostringstream流
//两个try-catch结构
//先只把文字解析成"原始记录"，整份解析成功后再统一建对象。的操作