#pragma once

#include <string>

class Loan {
public:
    Loan(int loanId, const std::string& equipId, const std::string& borrower,
        int qty, int borrowDay, int dueDay, int returnedDay = -1);
    //显示值
    int loanId() const { return loanId_; }
    const std::string& equipId() const { return equipId_; }
    const std::string& borrower() const { return borrower_; }
    int qty() const { return qty_; }
    int borrowDay() const { return borrowDay_; }
    int dueDay() const { return dueDay_; }
    int returnedDay() const { return returnedDay_; }
    //归还
    void markReturned(int today) { returnedDay_ = today; }
    //逾期以及处理
    bool isReturned() const { return returnedDay_ != -1; }
    bool isOverdue(int today) const { return !isReturned() && today > dueDay_; }
    int overdueDays(int today) const;
    double lateFee(int today, double feePerDay) const;

private:
    int loanId_;
    std::string equipId_;
    std::string borrower_;
    int qty_;
    int borrowDay_;
    int dueDay_;
    int returnedDay_;//-1表示未还
};

//ai use:
//isReturned()和isOverdue(int today)没加const导致overdueDays() const调用时报错；
