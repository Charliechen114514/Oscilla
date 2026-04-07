# Oscilla

基于 C++23 和 Qt6 构建的电化学实验控制与数据分析桌面应用。

Oscilla 通过串口连接电化学仪器，实时采集电压-电流数据，并提供数字信号处理与曲线拟合功能，用于循环伏安法分析。

## 功能特性

- **串口通信** — 自动枚举可用端口，可配置波特率 / 数据位 / 停止位 / 校验位，基于文本协议发送实验参数（初始电位、峰电位、扫描速率、扫描段数、静置时间）
- **实时绘图** — 基于 Qt Charts 的电压-电流实时曲线，显示上升/下降段及电阻，峰值点标注
- **数字滤波器** — 恒等滤波（直通）、4 阶 Butterworth 低通 IIR（9 档预设截止频率）、自适应增益标量 Kalman 滤波器、优化 Kalman 滤波器（Butterworth 预滤波 + Kalman 校正）
- **信号处理工具箱** — DFT / FFT（Cooley-Tukey 基-2）、实数 DFT / RFFT、循环卷积（2 的幂次长度使用 FFT 加速）
- **数学库** — 动态矩阵，支持 Strassen / Coppersmith-Winograd 乘法、LU / LUP / Cholesky 分解与线性求解器；多项式最小二乘拟合（支持约束点）；离散曲线分治求交（AABB 快速排斥）；固定容量循环缓冲区

## 项目结构

```
Oscilla/
├── CMakeLists.txt          # 顶层 CMake（Qt6, C++23）
├── main.cpp                # 应用程序入口
├── base/
│   ├── serial_manager.h    # 串口通信与协议解析
│   └── serial_manager.cpp
├── ui/
│   ├── main_window.h/cpp   # 主窗口与实验控制逻辑
│   ├── plot_widget.h/cpp   # 可复用图表组件
│   ├── forms/              # Qt Designer .ui 文件
│   └── res/                # QSS 样式表与资源文件
├── math/
│   ├── matrix.hpp          # 矩阵类与线性代数
│   ├── ring_buffer.hpp     # 循环缓冲区 / 滑动窗口
│   ├── dsp.hpp             # DFT, FFT, RFFT, 循环卷积, 滤波器基类
│   ├── filter.hpp          # Butterworth, Kalman, 优化 Kalman 滤波器
│   ├── discrete_curve.hpp  # 离散曲线交点计算
│   └── curve_fit.hpp       # 多项式拟合与求值
└── test/
    └── test_*.cpp          # Catch2 单元测试
```

## 构建

### 依赖

- CMake >= 3.26
- C++23 编译器（GCC 13+、Clang 17+、MSVC 19.35+）
- Qt6（Core、Gui、Widgets、Charts、SerialPort）

### 编译

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

### 运行测试

```bash
cd test
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

测试框架使用 [Catch2](https://github.com/catchorg/Catch2) v3.7.1，由 CMake 自动拉取。

## 架构

```
┌─────────────┐     串口      ┌────────────────┐
│  电化学仪器  │ ◄────────────► │ SerialManager  │
└─────────────┘                └───────┬────────┘
                                       │ Qt 信号
                                       ▼
┌──────────────────────────────────────────────────┐
│                  MainWindow                      │
│  ┌─────────────┐  ┌──────────┐  ┌─────────────┐ │
│  │ PlotWidget   │  │  滤波器   │  │  曲线拟合    │ │
│  │ (Qt Charts)  │  │ (math/)  │  │   (math/)   │ │
│  └─────────────┘  └──────────┘  └─────────────┘ │
└──────────────────────────────────────────────────┘
```

应用采用分层架构：
- **base/** 负责硬件通信（串口枚举、协议解析）
- **math/** 提供纯头文件、基于模板的 DSP 与线性代数，零外部依赖
- **ui/** 实现 Qt 前端，负责实时可视化与用户交互
