# 恶魔轮盘 (Devil's Roulette) - 编译运行说明

## 项目简介

本项目是南开大学大一C++课程大作业，实现了Steam游戏《恶魔轮盘》的简化复刻版。

## 游戏规则概述

- 玩家与NPC（恶魔）进行俄罗斯轮盘赌对决
- 霰弹枪装弹规则：每轮随机装入实弹和空包弹
- 轮次结构：第一轮2-4发/无道具，第二轮4-8发/2道具，第三轮8发/4道具
- 胜利条件：必须连胜三轮才算最终胜利

## 项目结构

```
devils_roulette/
├── devils_roulette.pro    # Qt项目配置文件
├── main.cpp               # 程序入口
├── mainwindow.h           # 主窗口类头文件
├── mainwindow.cpp         # 主窗口类实现
├── game.h                 # 游戏核心类头文件
├── game.cpp               # 游戏核心类实现
├── player.h               # 玩家类头文件
├── player.cpp             # 玩家类实现
├── gun.h                  # 枪/子弹类头文件
├── gun.cpp                # 枪/子弹类实现
├── prop.h                 # 道具类定义
└── README.md              # 编译运行说明
```

## Qt环境配置与编译

### 方法一：Qt Creator（推荐）

1. 安装Qt 5或Qt 6开发环境（包含Qt Creator）
2. 打开Qt Creator
3. 选择"文件" → "打开文件或项目"
4. 选择`devils_roulette.pro`文件
5. 选择合适的Qt版本套件（Desktop Qt 5.x.x或Qt 6.x.x）
6. 点击"配置项目"
7. 点击左下角"运行"按钮或按Ctrl+R编译运行

### 方法二：Visual Studio + Qt VS Toolkit

1. 安装Visual Studio 2019/2022
2. 安装Qt 5或Qt 6（建议安装到默认路径如C:\Qt）
3. 安装Qt VS Toolkit扩展
4. 打开Visual Studio
5. 选择"Extensions" → "Qt VS Tools" → "Open Qt Project File"
6. 选择`devils_roulette.pro`文件
7. 设置Qt版本后点击"OK"
8. 按F5或Ctrl+F5编译运行

### 方法三：命令行编译

```bash
# 进入项目目录
cd devils_roulette

# 设置Qt环境变量（以Qt 5.15.2为例）
set QTDIR=C:\Qt\5.15.2\msvc2019_64
set PATH=%QTDIR%\bin;%PATH%

# 使用qmake生成Makefile
qmake -o Makefile devils_roulette.pro

# 使用nmake编译（Visual Studio环境）
nmake

# 运行程序
.\release\devils_roulette.exe
```

## 核心类说明

### Game类 (game.h/game.cpp)
- 游戏主控制器，管理所有游戏逻辑
- 核心函数：
  - `startGame()`: 开始新游戏
  - `shootToSelf()`: 向自己射击
  - `shootToNPC()`: 向NPC射击
  - `playerUseProp(int)`: 使用道具
  - `npcDecideAction()`: NPC决策

### Player类 (player.h/player.cpp)
- 表示玩家或NPC，拥有血量和道具
- 核心函数：`takeDamage()`, `heal()`, `addProp()`, `removeProp()`

### Gun类 (gun.h/gun.cpp)
- 管理霰弹枪的子弹
- 核心函数：`loadBullets()`, `getCurrentBullet()`, `popCurrentBullet()`

### Prop类 (prop.h)
- 道具结构，定义5种道具类型和效果

### MainWindow类 (mainwindow.h/mainwindow.cpp)
- Qt界面主窗口，管理所有UI元素
- 处理用户输入，响应游戏事件

## 道具效果

| 道具 | 效果 |
|------|------|
| 手铐 | 本回合结束后，下一轮仍由当前玩家开枪 |
| 放大镜 | 查看当前子弹类型（实弹/空包弹） |
| 手锯 | 如果射出实弹，伤害+1 |
| 香烟 | 恢复1点血量 |
| 啤酒 | 退出当前子弹，该子弹作废 |

## 游戏流程

1. **开始界面**: 显示游戏标题和规则说明
2. **第1轮**: 2-4发子弹，无道具
3. **第2轮**: 4-8发子弹，每人随机获得2个道具
4. **第3轮**: 固定8发子弹，每人随机获得4个道具
5. **结束界面**: 显示胜利/失败结果，可重新开始或退出

## 代码特点

- ✅ **严格遵循要求**：子弹装填规则、道具效果、轮次难度递增全部实现
- ✅ **中文注释**：关键函数、核心逻辑都有详细中文注释
- ✅ **命名规范**：见名知意，符合课程要求
- ✅ **Qt信号槽**：使用`signals/slots`实现状态同步
- ✅ **状态机清晰**：`GameState`枚举管理游戏状态切换

## 编译注意事项

1. 确保Qt环境正确安装（Qt 5.12及以上版本）
2. 项目使用C++11标准，需在项目配置中启用
3. 编译前需配置正确的Qt版本和构建套件
4. 如果遇到编译错误，请检查Qt环境变量是否正确设置

## 作者

南开大学大一C++课程大作业
