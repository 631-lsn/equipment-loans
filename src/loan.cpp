#include "loan.hpp"

#include <stdexcept>

using namespace std;

Loan::Loan(int loanId, const string& equipId, const string& borrower,
           int qty, int borrowDay, int dueDay, int returnedDay)
    : loanId_(loanId), equipId_(equipId), borrower_(borrower),
      qty_(qty), borrowDay_(borrowDay), dueDay_(dueDay), returnedDay_(returnedDay)
    {
        if (loanId_ < 1001) throw invalid_argument("借出单号必须从1001起");
        if (equipId_.empty()) throw invalid_argument("缺少设备id");
        if (borrower_.empty() || borrower_.size()>20) throw invalid_argument("借用人姓名1到20个字符");
        if (borrower_.find(',') != string::npos)
        throw invalid_argument("借用人姓名不能包含半角逗号（存档格式限制）");
        if (qty_ < 1 || qty_ > 99) throw invalid_argument("借出数量必须在 1..99 之间");
        if (borrowDay_ < 1) throw invalid_argument("借出日必须 >= 1");
        if (dueDay_ < borrowDay_) throw invalid_argument("到期日不能早于借出日");
        if (returnedDay_ != -1 && returnedDay_ < borrowDay_) throw invalid_argument("归还日不能早于借出日");
    }

int Loan::overdueDays(int today) const {
    if (isReturned() || today <= dueDay_) return 0;
    return today - dueDay_;
}

double Loan::lateFee(int today, double feePerDay) const {
    return overdueDays(today) * feePerDay;
}

//ai use:
//1. qty等重复变量在不同类中反复检查的必要性
//2.main.cpp检查模块