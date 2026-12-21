#pragma once

#include <memory>
#include <string>
#include <vector>

#include "equipment.hpp"
#include "loan.hpp"

class LoanDesk {
public:
    LoanDesk();
    
    //设备台账
    bool addEquipment(std::unique_ptr<Equipment> eq);
    Equipment* findById(const std::string& id); //供可改equipment的函数调用
    const Equipment* findById(const std::string& id) const; //供const desk调用（只读）
    std::vector<const Equipment*> searchByName(const std::string& keyword) const; //先用 findById 试精确 ID，没命中再用 searchByName; 名称关键词子串匹配（ASCII 不区分大小写）；关键词为空 → 全部
    
    //借出：成功则返回借出单号；拒绝返回-1 且状态不变
    int lend(const std::string& equipId, const std::string& borrower,
             int qty, int today);

    //归还：单号不存在/以归还--> false 且状态不变；成功时lateFee输出滞纳金（lateFee 是"留给函数往回写结果的空位"）
    bool giveBack(int loanId, int today, double& lateFee);
    
    //查账单
    const Loan* findLoan(int loanId) const;
    std::vector<const Loan*> loansOf(const std::string& borrower) const; //按借出日升序
    std::vector<const Loan*> overdueList(int today) const;
    double totalLateFee(int today) const;
    
    //show
    const std::vector<std::unique_ptr<Equipment> >& equipments() const { return equipments_; }
    const std::vector<Loan>& loans() const { return loans_; }
    int nextLoanId() const { return nextLoanId_; }

    //供storage
    bool addLoan(const Loan& loan); // 单号重复或设备不存在 → false

private:
    std::vector<std::unique_ptr<Equipment> > equipments_;//存在多态，需要指针，且自动delete
    std::vector<Loan> loans_;
    int nextLoanId_;
};


//ai use:
//使用unique_ptr来负责多态的生命周期
//提示findById的const与非const版本
