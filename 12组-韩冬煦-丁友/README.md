# Equipment Loans · 设备借还管理系统

**第 12 组课程作业** —— 一个用 C++11 编写的离线命令行程序，用于管理相机、麦克风、三脚架等设备的库存与借还。程序支持查看库存、借出设备、归还设备、按库存上限查找低库存设备，以及把当前库存保存到文本文件并在下次运行时重新载入。

| 项目 | 内容 |
| --- | --- |
| 小组 | 第 12 组 |
| 成员 | 韩冬煦、丁友 |
| 编程语言 | C++11（仅使用标准库） |
| 运行方式 | 控制台 / 命令行交互 |
| 数据存储 | 本地文本文件 `equipment_data.txt` |
| 演示文稿 | [docs/equipment_loans_presentation.pptx](docs/equipment_loans_presentation.pptx) |
| 完整作业压缩包 | [release/12组-韩冬煦-丁友-作业.zip](release/12组-韩冬煦-丁友-作业.zip) |

## 一、小组成员与分工

| 成员 | 主要分工 | 对应代码 / 文件 |
| --- | --- | --- |
| **丁友**（You Ding） | 设计并实现 `EquipmentItem` 设备类；实现借出 / 归还的数量校验与边界处理；编写并执行边界测试用例 | `equipment_loans.cpp` 中的 `EquipmentItem` 类 |
| **韩冬煦**（Dongxu Han） | 设计并实现 `EquipmentInventory` 库存管理类；实现 `main` 菜单与交互流程；实现保存 / 加载功能；制作演示文稿 | `equipment_loans.cpp` 中的 `EquipmentInventory` 类、`main()`；`docs/equipment_loans_presentation.pptx` |
| **共同** | 程序联调、测试记录整理、文档与课堂演示 | `README.md`、测试记录、演示文稿 |

具体到函数：

- **丁友**：`EquipmentItem` 的构造函数，`getId()`、`getName()`、`getStock()`、`getTotal()` 访问器，`borrow(int quantity)` 与 `giveBack(int quantity)`；以及正常借还、恰好借完、超量借出、负数数量等测试用例。
- **韩冬煦**：`EquipmentInventory` 的 `addItem()`、`findItem()`、`showAll()`、`borrowItem()`、`returnItem()`、`findLowStock()`、`save()`、`load()`；`main()` 中的菜单循环与 `switch` 分支；PPT 制作与演示。

分工依据见原始记录 [docs/individual_contributions.txt](docs/individual_contributions.txt)。

### AI 使用说明

原小组报告中说明：ChatGPT 被用于建议入门级的类结构、起草注释 / README / 幻灯片内容以及检查边界情况；小组成员编译并测试了最终采用的代码，并能解释每个函数的作用。

本次仓库整理基于小组提交的压缩包：调整了目录结构、重写了 README 并重新打包压缩包，程序源码与演示文稿内容保持原样。本组全部文件集中放在仓库的 `12组-韩冬煦-丁友/` 目录中，未改动仓库根目录及其他小组的文件。

## 二、项目详情

### 2.1 功能与菜单

程序启动时预设三种设备：

| 编号 | 名称 | 初始可用 / 总数 |
| --- | --- | --- |
| `CAM1` | Camera（相机） | 5 / 5 |
| `MIC1` | Microphone（麦克风） | 3 / 3 |
| `TRI1` | Tripod（三脚架） | 4 / 4 |

主菜单：

| 选项 | 菜单项 | 功能说明 |
| --- | --- | --- |
| `1` | Show inventory | 显示每种设备的编号、名称、可用数量 / 总数量 |
| `2` | Borrow equipment | 输入设备编号和数量。数量为正且不超过可用库存时输出 `Accepted` 并扣减库存；否则输出 `Rejected`，库存保持不变 |
| `3` | Return equipment | 输入设备编号和数量。数量为正且归还后不超过总数时输出 `Accepted` 并恢复库存；否则输出 `Rejected` |
| `4` | Find low stock | 输入库存上限 `limit`，列出当前可用库存小于等于 `limit` 的设备 |
| `5` | Save | 把当前库存保存到当前目录的 `equipment_data.txt` |
| `6` | Load | 从 `equipment_data.txt` 读取并恢复库存 |
| `0` | Exit | 退出程序。**退出时不会自动保存**，需要先选择 `5` 保存 |
| 其他 | — | 输出 `Unknown choice.` 后重新显示菜单；输入非数字或输入结束也会退出 |

### 2.2 类设计

#### `EquipmentItem`：表示一种设备

- **私有成员**：`id`（编号）、`name`（名称）、`stock`（当前可用数量）、`total`（总数量）。库存只能通过成员函数修改，外部无法直接改动。
- **构造函数** `EquipmentItem(itemId, itemName, amount)`：初始时 `stock = total = amount`。
- **`borrow(int quantity)`**：若 `quantity <= 0` 或 `quantity > stock`，返回 `false`，库存不变；否则 `stock -= quantity`，返回 `true`。
- **`giveBack(int quantity)`**：若 `quantity <= 0` 或 `stock + quantity > total`，返回 `false`，库存不变；否则 `stock += quantity`，返回 `true`。

#### `EquipmentInventory`：管理全部设备

- **`vector<EquipmentItem> items`**：按值保存所有设备类型。
- **`findItem(id)`**：在 `items` 中线性查找编号匹配的设备，找到返回指针，找不到返回 `nullptr`。
- **`showAll()`**：以 `ID / Name / Available/Total` 表格形式打印库存。
- **`borrowItem(id, quantity)` / `returnItem(id, quantity)`**：先按编号查找设备，再调用对应 `EquipmentItem` 的 `borrow()` / `giveBack()` 完成校验与修改；编号不存在时返回 `false`。
- **`findLowStock(limit)`**：遍历所有设备，打印 `stock <= limit` 的设备。
- **`save(filename)`**：把每台设备写成一行 `id name stock total`；文件无法打开时返回 `false`。
- **`load(filename)`**：打开文件后清空当前列表，逐行读取 `id name stock total`。先按总数量构造设备对象，再借出 `total - stock` 台，从而恢复保存时的可用库存。文件不存在或没有读到任何设备时返回 `false`。

#### `main()`：程序入口与交互

创建 `EquipmentInventory` 对象，加入三种预设设备，然后循环打印菜单、读取用户选择并用 `switch` 分发到对应操作；选择 `0` 或输入结束时退出。

#### 对象所有权与生命周期

`EquipmentInventory` 通过 `vector<EquipmentItem>` 按值持有所有设备对象，不需要手动 `new` / `delete`，也不使用裸动态内存。设备对象随 `vector` 自动创建、复制与销毁；`findItem()` 返回的指针只在当次操作中临时使用，使用期间不会向 `vector` 添加新元素。

### 2.3 数据文件格式

保存文件为纯文本 `equipment_data.txt`，每行一台设备，字段之间用空格分隔：

```text
<id> <name> <stock> <total>
```

示例：

```text
CAM1 Camera 4 5
MIC1 Microphone 3 3
TRI1 Tripod 4 4
```

注意：

- 文件保存在程序运行时的**当前工作目录**，位置随启动目录变化。
- 读取时使用 `>>` 按空白分割字段，因此设备名称中不能包含空格。
- 该文件由选项 `5` 显式保存产生；只选 `0` 退出不会写入文件。

### 2.4 测试记录

| 用例 | 起始状态 | 输入 / 操作 | 预期结果 | 结果 |
| --- | --- | --- | --- | --- |
| 初始化显示 | 新库存 | 选择 `1` Show | 显示 `CAM1 Camera 5/5`、`MIC1 3/3`、`TRI1 4/4` | 通过 |
| 正常借出 | Camera 可用 5 | Borrow `CAM1 2` | 输出 `Accepted`，剩余 3 | 通过 |
| 边界借出 | Camera 可用 3 | Borrow `CAM1 3` | 输出 `Accepted`，剩余 0 | 通过 |
| 超量借出被拒绝 | Camera 可用 3 | Borrow `CAM1 4` | 输出 `Rejected`，仍为 3 | 通过 |
| 非法数量被拒绝 | Camera 可用 3 | Borrow `CAM1 -1` | 输出 `Rejected`，仍为 3 | 通过 |
| 保存并重新加载 | Camera 可用 3 | 选择 `5` 保存，重启后选择 `6` 加载 | 库存恢复为 3 | 通过 |
| 归还设备 | Camera 可用 0 | Return `CAM1 1` | 输出 `Accepted`，剩余 1 | 通过 |

整理仓库时使用 Windows + g++ 16.1.0（MSYS2 UCRT64）配合 `-std=c++11 -Wall -Wextra -pedantic` 重新编译，编译通过且无警告；并按上表核心用例做了脚本化回归测试，结果与记录一致。

## 三、仓库结构

```text
12组-韩冬煦-丁友/
├── README.md                              # 项目说明（分工、详情、运行步骤）
├── .gitignore                             # 忽略编译产物与本地存档
├── equipment_loans.cpp                    # 程序源码（单文件，C++11）
├── docs/
│   ├── equipment_loans_presentation.pptx  # 课堂演示文稿（共 10 页）
│   └── individual_contributions.txt       # 原始个人分工说明
└── release/
    └── 12组-韩冬煦-丁友-作业.zip           # 整理后的完整作业压缩包（含源码、预编译 exe、文档）
```

## 四、运行步骤

### 4.1 环境要求

- 支持 C++11 的 `g++` 编译器（Windows 推荐 MSYS2 / MinGW-w64，Linux / macOS 使用系统自带或安装的 g++）。
- 只依赖 C++ 标准库，不需要安装第三方库。
- 程序界面为英文，普通命令行窗口即可运行。

### 4.2 方式一：从源码编译运行（推荐）

先进入本组目录，以下命令均在本目录（`12组-韩冬煦-丁友/`）下执行：

```bash
cd "12组-韩冬煦-丁友"
```

**Windows（PowerShell 或 CMD，MinGW g++）：**

```powershell
g++ -std=c++11 -Wall -Wextra -pedantic equipment_loans.cpp -o equipment_loans.exe
.\equipment_loans.exe
```

如果提示找不到 `g++`，请先打开 MSYS2 / MinGW 终端，或把 MinGW 的 `bin` 目录（例如 `C:\msys64\ucrt64\bin`）加入 `PATH`。

**Linux / macOS：**

```bash
g++ -std=c++11 -Wall -Wextra -pedantic equipment_loans.cpp -o equipment_loans
./equipment_loans
```

### 4.3 方式二：直接运行压缩包中的 exe（仅 Windows）

解压 `release/12组-韩冬煦-丁友-作业.zip`，进入 `equipment_loans_project` 目录，双击 `equipment_loans.exe`，或在命令行中运行：

```powershell
.\equipment_loans.exe
```

> `equipment_data.txt` 会保存在程序运行时的当前目录。建议在解压后的目录中运行；如果在其他目录运行，存档也会生成在那个目录。

### 4.4 操作演示

运行后按菜单提示输入数字并回车。一次完整演示流程如下（括号内为应看到的关键输出）：

1. 输入 `1`：查看初始库存，显示 `CAM1 Camera 5/5`、`MIC1 Microphone 3/3`、`TRI1 Tripod 4/4`。
2. 输入 `2`，再输入 `CAM1 2`：输出 `Accepted`；再次输入 `1` 可以看到 `CAM1 Camera 3/5`。
3. 输入 `2`，再输入 `CAM1 4`：输出 `Rejected`（可用库存只有 3，库存保持 `3/5`）。
4. 输入 `2`，再输入 `CAM1 -1`：输出 `Rejected`（数量必须为正，库存不变）。
5. 输入 `3`，再输入 `CAM1 1`：输出 `Accepted`；再次输入 `1` 可以看到 `CAM1 Camera 4/5`。
6. 输入 `4`，再输入 `3`：显示 `Items with stock <= 3:`，并列出 `MIC1 - Microphone (3 left)`。
7. 输入 `5`：输出 `Accepted`，当前目录生成 `equipment_data.txt`。
8. 输入 `0` 退出；重新运行程序后输入 `6`：输出 `Accepted`，再输入 `1` 可以看到 `CAM1 Camera 4/5` 已恢复。

保存后的 `equipment_data.txt` 示例：

```text
CAM1 Camera 4 5
MIC1 Microphone 3 3
TRI1 Tripod 4 4
```

PowerShell 脚本化快速体验（在可执行文件所在目录运行）：

```powershell
@("1","2","CAM1 2","1","2","CAM1 4","2","CAM1 -1","3","CAM1 1","4","3","5","0") | .\equipment_loans.exe
```

## 五、常见问题

- **选择 `6` Load 后输出 `Rejected`**：当前目录下没有 `equipment_data.txt` 或文件为空。请先选择 `5` 保存，或确认程序启动目录与存档所在目录一致。
- **重启后数据没有恢复**：程序不会自动加载存档，需要选择 `6`；同时注意退出前要先选择 `5` 保存，直接选 `0` 退出不会保存。
- **想回到初始库存**：删除当前目录的 `equipment_data.txt` 后重新启动程序，程序会从预设的 `5 / 3 / 4` 开始。
- **设备名称能带空格吗**：不能。存档读取使用 `>>` 按空白分割字段，名称中有空格会导致读取错位。
