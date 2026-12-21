#pragma once

#include <string>

class Equipment {
public:
    Equipment(const std::string& id, const std::string& name, int total);
    virtual ~Equipment();
    //显示状态
    const std::string& id() const { return id_; }
    const std::string& name() const { return name_; }
    int total() const { return total_; }
    int borrowed() const { return borrowed_; }
    int available() const { return total_ - borrowed_; }
    //动作(qty非法或不足返回false)
    bool borrow(int qty);
    bool giveBack(int qty);
    bool restoreBorrowed(int n); //from storage load
    //equipment之间的差异
    virtual std::string typeTag() const = 0;
    virtual int maxLoanDays() const = 0;
    virtual double lateFeePerDay() const = 0;

private:
    std::string id_;
    std::string name_;
    int total_;
    int borrowed_;
};

class Camera : public Equipment {
public:
    Camera(const std::string& id, const std::string& name, int total)
        : Equipment(id, name, total) {}
    std::string typeTag() const override { return "Camera"; }
    int maxLoanDays() const override { return 7; }
    double lateFeePerDay() const override { return 20.0;}
};

class Laptop : public Equipment {
public:
    Laptop(const std::string& id, const std::string& name, int total)
        : Equipment(id, name, total) {}
    std::string typeTag() const override { return "Laptop"; }
    int maxLoanDays() const override { return 14; }
    double lateFeePerDay() const override { return 50.0;}
};

class Projector : public Equipment {
public:
    Projector(const std::string& id, const std::string& name, int total)
        : Equipment(id, name, total) {}
    std::string typeTag() const override { return "Projector"; }
    int maxLoanDays() const override { return 3; }
    double lateFeePerDay() const override { return 30.0;}
};

//AIhelps or 优化：
//1. override检查编译
//2. 提供具体设备例子以及差异
//3. 提醒restoreBorrowed函数，用于重载storage
//4. virtual析构
//5. 提醒在hpp统一用std::,在cpp文件统一用using namespace std;规范

