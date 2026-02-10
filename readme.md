文件结构概览

spi_core.h: 【头文件】 定义所有结构体和标准 API 接口。

spi_core.c: 【核心层】 实现框架逻辑，负责调度。

spi_controller_mock.c: 【控制器层】 模拟底层硬件行为（用 printf 代替寄存器操作）。

main.c: 【设备/应用层】 模拟业务逻辑，调用框架接口。

build_and_run.sh: 【编译脚本】 用于一键编译和运行。
# general_driver_frame
