#include "loan_desk.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

using namespace std;

namespace {

std::string toLowerAscii(const string& s) {
    string r = s;
    for (string::size_type i = 0; i < r.size(); i++) {
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = static_cast<char>(r[i]-'A'+'a'); 
    }
    return r;
}
bool earlierLoan(const Loan* a, const Loan* b) {
    if (a->borrowDay() != b->borrowDay()) return a->borrowDay() < b->borrowDay();
    return a->loanId() < b->loanId();
}
} //namespace


LoanDesk::LoanDesk() : nextLoanId_(1001) {}

bool LoanDesk::addEquipment(unique_ptr<Equipment> eq) {
    if (!eq) return false;
    if (findById(eq->id()) != nullptr) return false;
    equipments_.push_back(std::move(eq)); //unique_ptr 不能拷贝（不然两个 unique_ptr 指向同一台设备，会双重 delete）；
//所以只能"搬"——用 std::move(eq) 把它转成右值，vector::push_back(T&&) 这个重载会调用 unique_ptr 的移动构造函数，把内部指针搬过去。
    return true;
}

Equipment* LoanDesk::findById(const string& id) {
    for (size_t i = 0; i < equipments_.size(); ++i) {
        if (equipments_[i]->id() == id) return equipments_[i].get(); //get返回unique_ptr内部存的裸指针
    }
    return nullptr;
}

const Equipment* LoanDesk::findById(const string& id) const {
    for (size_t i = 0; i < equipments_.size(); ++i) {
        if (equipments_[i]->id() == id) return equipments_[i].get(); //get返回unique_ptr内部存的裸指针
    }
    return nullptr;
}

vector<const Equipment*> LoanDesk::searchByName(const string& keyword) const {
    vector<const Equipment*> hits;
    const string key = toLowerAscii(keyword);
    for (size_t i = 0; i < equipments_.size(); i++) {
        const Equipment* eq = equipments_[i].get();
        if (key.empty() || toLowerAscii(eq->name()).find(key) != string::npos) {
            hits.push_back(eq);
        }
    }
    return hits;
}

int LoanDesk::lend(const string& equipId, const string& borrower,
                   int qty, int today) {
    Equipment* eq = findById(equipId);
    if(eq == nullptr) return -1;
    if(qty < 1 || qty > 99) return -1;
    if(borrower.empty() || borrower.size() > 20) return -1;
    if(borrower.find(',') != string::npos) return -1;
    if(today < 1) return -1;
    if(qty > eq->available()) return -1;
    if(!eq->borrow(qty)) return -1;

    const int id = nextLoanId_;
    loans_.push_back(Loan(id, eq->id(), borrower, qty, today, today+eq->maxLoanDays()));
    nextLoanId_++;
    return id;
}

bool LoanDesk::giveBack(int loanId, int today, double& lateFee) {
    lateFee = 0.0;
    for (size_t i = 0; i < loans_.size(); ++i) {
        Loan& loan = loans_[i];
        if (loan.loanId() != loanId) continue;
        if (loan.isReturned()) return false; //重复归还
        if (today < loan.borrowDay()) return false; //归还日早于借出日
        Equipment* eq = findById(loan.equipId());
        if (eq == nullptr) return false;
        if (!eq->giveBack(loan.qty())) return false;

        lateFee = loan.lateFee(today, eq->lateFeePerDay());
        loan.markReturned(today);
        return true;
    }
    return false; //单号不存在
}

const Loan* LoanDesk::findLoan(int loanId) const {
    for (size_t i = 0; i < loans_.size(); i++) {
        if (loans_[i].loanId() == loanId) return &loans_[i];
    }
    return nullptr;
}

vector<const Loan*> LoanDesk::loansOf(const string& borrower) const {
    vector<const Loan*> result;
    for (size_t i = 0; i < loans_.size(); i++) {
        if (loans_[i].borrower() == borrower) result.push_back(&loans_[i]);
    }
    stable_sort(result.begin(), result.end(), earlierLoan); //按借出日升序
    return result;
}

vector<const Loan*> LoanDesk::overdueList(int today) const {
    vector<const Loan*> result;
    for (size_t i = 0; i < loans_.size(); i++) {
        if (loans_[i].isOverdue(today)) result.push_back(&loans_[i]);
    }
    return result;
}

double LoanDesk::totalLateFee(int today) const {
    double total = 0.0;
    for (size_t i = 0; i < loans_.size(); i++) {
        const Loan& loan = loans_[i];
        if (!loan.isOverdue(today)) continue;
        const Equipment* eq = findById(loan.equipId());
        if (eq != nullptr) total += loan.lateFee(today, eq->lateFeePerDay());
    }
    return total;
}

bool LoanDesk::addLoan(const Loan& loan) {
    if (findLoan(loan.loanId()) != nullptr) return false; //已有
    if (findById(loan.equipId()) == nullptr) return false;
    loans_.push_back(loan);
    if (loan.loanId() >= nextLoanId_) nextLoanId_ = loan.loanId() + 1; //加载storage时纠正nextLoanId_
    return true;
}

//ai use
//move;move 这种"转换型"标准函数建议显式写成 std::move，即使你已经写了 using namespace std;
//stable_sort
//存储数据的逻辑关系