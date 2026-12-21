# Equipment Loans · 设备借还柜台

A C++11 console app for lending cameras, laptops and projectors. It tracks available stock, shows overdue loans and saves the desk to a text file. The menus are in Chinese.

用 C++11 写的设备借还系统。可以按设备或借用人查询，办理借出与归还，查看库存和逾期费用，退出时自动存档。

## Quick start · 快速开始

Use a C++11 compiler (Clang or GCC), GNU Make and a UTF-8 terminal on macOS or Linux. The program uses only the C++ standard library.

需要 C++11 编译器、GNU Make 和支持中文的 UTF-8 终端，无需第三方 C++ 库。

```sh
git clone https://github.com/631-lsn/equipment-loans.git
cd equipment-loans
make test
make demo
```

| Command | What it does | 用途 |
| --- | --- | --- |
| `make test` | Build the app and run all checks | 编译程序并运行全部测试 |
| `make demo` | Open a temporary copy of [the sample](data/sample.txt) | 体验样例，退出后丢弃改动 |
| `make run` | Use a persistent desk in `data/loans.txt` | 日常使用，自动读取和保存本地台账 |

<img src="figures/menu.png" width="440" alt="Chinese menu with options to add, search, report, lend, return, save or load, and exit">

**Try the sample.** Choose `3` and enter day `10`. Loan `1001` is two days late. Choose `5`, enter `10` and then `1001` to return the cameras. Run the report again. Available stock rises from 10 to 12 and the outstanding fee drops from ¥40 to ¥0.

**体验样例。** 运行 `make demo`，依次输入 `3`、`10` 查看第 10 天的报表。再依次输入 `5`、`10`、`1001` 归还相机。重新查看报表，可借总数从 10 变为 12，未结滞纳金从 40 元降为 0 元。

## One camera loan · 一笔相机借还

This separate test starts with five cameras and an empty loan book. The screenshots show the same transaction before and after a restart.

下面是另一组实测。台账里只有 5 台相机，借出后保存并重启，再查看报表和办理归还。

**Day 1 · 第 1 天**　Two cameras go out on loan 1001, due on day 8. 借出 2 台，第 8 天到期。

<img src="figures/lend.png" width="700" alt="Loan 1001 for two cameras created on day 1 and due on day 8">

**Day 10 · 第 10 天**　Three remain available. The fee is charged once per loan. 还有 3 台可借。滞纳金按单计算，逾期 2 天 × 每天 20 元 = 40 元。

<img src="figures/report.png" width="700" alt="Day 10 report showing three cameras available and a 40 yuan late fee">

**Return · 归还**　The desk calculates the fee before closing the loan. Once the loan is closed, its overdue days become zero. 程序先结算费用再标记归还，因为已归还的单据逾期天数会变为零。

<img src="figures/return.png" width="600" alt="Successful return of loan 1001 with a fee of 40 yuan">

| Equipment 设备 | Loan period 借期 | Late fee per loan per day 每单每日滞纳金 |
| --- | ---: | ---: |
| Camera 相机 | 7 days | ¥20 |
| Laptop 笔记本电脑 | 14 days | ¥50 |
| Projector 投影仪 | 3 days | ¥30 |

Days are positive integers. A return closes the entire loan. The report only sums fees for open overdue loans.

日期用从 1 开始的天数表示。归还按整单处理，报表只统计仍未归还的逾期借单。

## How the classes fit together · 模块关系

```mermaid
classDiagram
    direction LR
    Equipment <|-- Camera
    Equipment <|-- Laptop
    Equipment <|-- Projector
    LoanDesk *-- Equipment : unique_ptr
    LoanDesk *-- Loan : by value
    Loan ..> Equipment : equipId
    Storage ..> LoanDesk : save and load
    class Equipment {
        <<abstract>>
        +available() int
        +maxLoanDays() int
        +lateFeePerDay() double
    }
    class Loan {
        +overdueDays(today) int
        +lateFee(today, rate) double
    }
    class LoanDesk {
        +lend(id, borrower, qty, today) int
        +giveBack(loanId, today, fee) bool
    }
```

I built and tested the project in this order. 开发时我按以下顺序逐步实现和测试。

| Module | Responsibility | 职责 |
| --- | --- | --- |
| [Equipment](src/equipment.hpp) | Holds stock. Each subclass sets its own period and fee. | 管理库存，三个派生类各自定义借期和费率。 |
| [Loan](src/loan.cpp) | Stores the equipment ID, borrower, quantity and days. | 用设备 ID 关联设备，记录借用人、数量和日期。 |
| [LoanDesk](src/loan_desk.cpp) | Owns equipment via `unique_ptr` and stores loans by value. | 协调库存与借单，拒绝超借和重复归还。 |
| [Storage](src/storage.cpp) | Reads a V1 file into a temporary desk before replacing the current one. | 先重建设备，再关联借单，整份载入成功后才替换台账。 |
| [main.cpp](app/main.cpp) | Reads menu input and calls the desk and storage functions. | 处理输入、分派菜单操作并在退出时保存。 |

## Verification · 实测记录

Run `make test` from the repository root. The checks run in a temporary directory under `build/` and leave local saves untouched.

在项目根目录执行 `make test` 即可复现。各组测试在临时目录中运行，不改动日常存档。

| Check | Observed result 实测结果 |
| --- | --- |
| [t1 · Inventory](tests/t1_equipment.cpp) | 5 → 3 → 3 available. 借出 2 台后尝试再借 4 台，库存保持 3 台。 |
| [t3 · Loans](tests/t3_loan_desk.cpp) | ¥40 on day 10. 归还恢复库存，重复归还失败。 |
| [t4 · Storage](tests/t4_storage.cpp) | Next ID 1003 after reload. 存档往返一致，能识别坏行并兼容 CRLF。 |
| [CLI · Restart](tests/check.sh) | 5 → 3 → 5 available. 重启后找回原借单，归还后未结费用清零。 |
| [CLI · Sample](tests/check.sh) | 3 equipment records, 2 loans. 按名称和借用人查询，保存结果与样例逐字节一致。 |

**Local data · 本地数据**　The program saves plain text on exit, including after a failed startup load. Keep a backup before editing a save by hand. Git ignores local files in `data/` except `sample.txt`.

存档是明文。若启动时载入失败，程序会以空库启动，退出时仍会自动保存。手动修改前请备份。仓库只跟踪样例文件，请勿把真实借用人资料写入样例。

## Background and AI use · 项目背景与 AI 使用

I wrote and tested the C++ code for a course project. My inline comments explain what I learned. I used ChatGPT and DeepSeek to discuss the class design, learn C++ and debug problems. They guided me through the file I/O layer. The notes at the ends of the source files give specific examples.

这是我的 C++ 课程项目。我手写并测试了程序，行内注释记录了自己的理解。我用 ChatGPT 和 DeepSeek 讨论类的设计、学习 C++ 和排查错误，文件读写部分全程参考了 AI 的指导。各模块末尾保留了具体的 AI 使用说明。

Codex helped prepare the repository, documentation, build commands and CLI checks. The published storage test uses relative paths.

发布时使用 Codex 整理仓库、编写文档、构建脚本和命令行测试，并将存档测试中的临时路径改为相对路径。

[MIT License](LICENSE) © 2026 Liu Shanni
