# PowerLink

电力通信网关程序（C 语言），由基础库 `comm` 与主程序 `TcsComm` 组成。

## 目录结构

- `TcsComm/comm/` 基础库源码（原 `comm_lib`，已并入主程序直接编译，不再生成静态库）
  - `inc/` 头文件
  - `src/` 源文件
- `TcsComm/include/` 公共头文件
- `TcsComm/src/` 主程序源码
  - `comtrade/` COMTRADE 录波
  - `console/` 调试控制台与板卡管理
  - `function/` 系统支撑（串口、网络、软总线、日志等）
  - `main/` 主程序入口
  - `protocol/` 通信规约（Modbus、DL/T645 等）
  - `rdb/` 实时数据库

## 构建（CMake）

平台通过 `CCENV` 变量选择：`gcc`（默认）、`fcu1104`、`fcu2601`、`MT6816`。

```sh
cmake -S . -B build -DCCENV=gcc
cmake --build build
```

输出：`TcsComm/bin/PowerLink`。

注：源码为 GBK 编码，GCC 编译时通过 `-w` 屏蔽编码相关警告。