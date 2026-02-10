#include <stdio.h>
#include <stdint.h>
#include <stdlib.h> // for free
#include "spi_core.h"
/*
=== 嵌入式 SPI 驱动框架模拟运行 ===

    [HW-Driver] 启用 SPI 控制器时钟... 寄存器复位完成。  <-- 控制器层初始化
[CORE] 新设备已注册: W25Q64_Flash (挂载于 Bus 0, CS 1)   <-- 核心层建立绑定

>>> [App] 请求读取 Flash ID...                          <-- 应用层发起请求
[CORE] 开始处理传输请求 -> 设备: W25Q64_Flash           <-- 核心层接管
    [HW-Driver] GPIO操作: 拉低(选中) CS引脚 [1]          <-- 核心层调用 Ops->set_cs
    [HW-Driver] 硬件正在搬运 4 字节数据...                <-- 核心层调用 Ops->transfer
    [HW-Driver] MOSI(发送): 9F 00 00 00                 <-- 控制器层模拟硬件行为
    [HW-Driver] GPIO操作: 拉高(释放) CS引脚 [1]          <-- 核心层调用 Ops->set_cs
[CORE] 传输结束                                         <-- 核心层完成任务
>>> [App] 读取结果: ID = A0 01 01                       <-- 应用层拿到数据
*/
// 声明外部函数来获取控制器 (模拟板级初始化)
extern struct spi_controller *create_mock_controller(int bus_id);

/**
 * @brief 模拟一个具体的设备驱动功能：读取 Flash ID
 * 所有的业务逻辑只依赖 spi_device 指针
 */
void flash_read_id(struct spi_device *flash)
{
    uint8_t cmd_buf[4] = {0x9F, 0x00, 0x00, 0x00}; // 0x9F 是读ID指令 + 3个Dummy字节
    uint8_t id_buf[4] = {0};

    struct spi_transfer xfer = {
        .tx_buf = cmd_buf,
        .rx_buf = id_buf,
        .len = 4
    };

    printf("\n>>> [App] 请求读取 Flash ID...\n");
    
    // 调用核心层 API
    spi_sync_transfer(flash, &xfer);

    printf(">>> [App] 读取结果: ID = %02X %02X %02X\n", id_buf[1], id_buf[2], id_buf[3]);
}

int main(void)
{
    printf("=== 嵌入式 SPI 驱动框架模拟运行 ===\n\n");

    // 1. 系统初始化阶段：加载底层控制器驱动
    // (对应 Linux 的 module_init)
    struct spi_controller *spi0 = create_mock_controller(0);

    // 2. 设备注册阶段：发现板子上有个 Flash，挂在 SPI0 的 CS 1 引脚上
    // (对应 Linux Device Tree 的解析过程)
    struct spi_device *my_flash = spi_new_device(spi0, "W25Q64_Flash", 1);

    // 3. 业务运行阶段：执行设备驱动逻辑
    flash_read_id(my_flash);

    // 4. 清理 (模拟系统关机)
    free(my_flash);
    free(spi0);
    
    printf("\n=== 运行结束 ===\n");
    return 0;
}
/*
一个优秀的嵌入式驱动框架通常遵循 "设备 (Device) - 总线/控制器 (Bus/Controller) - 驱动 (Driver)" 的模型（类似 Linux 或 RT-Thread 的设计）。

我们可以将其分为三层，数据流像“三明治”一样传递：

1. 硬件抽象层 / 控制器层 (Controller Layer)
定位： 最底层，直接和芯片内部的 IP 核（如 SPI 控制器、I2C 控制器）打交道。它只负责“怎么发数据”，不关心“发给谁”或“发什么”。

核心结构体： Controller（控制器/适配器结构体）。

包含功能：

硬件基地址：IP 核的寄存器基地址。

同步机制：互斥锁（Mutex）或信号量，防止多线程同时操作同一个控制器。

操作函数集（Ops）：一组函数指针（V-Table），指向具体的底层操作（如 init, transfer_byte, enable_dma）。

传递方式： 作为“父对象”存在，被上层设备引用。

2. 核心层 / 协议层 (Core/Bus Layer)
定位： 中间层，负责定义标准。它规定了该类外设（如 SPI）通用的通信时序、数据格式和 API 接口。它连接了底层的控制器和上层的设备。

核心结构体： Ops（操作方法结构体）和 Message（传输消息结构体）。

包含功能：

统一接口：定义标准 API，如 spi_write_then_read，上层应用只调用这个。

逻辑处理：处理片选（CS）逻辑、数据位宽转换、FIFO 管理等通用逻辑。

传递方式： 通过函数参数传递。核心层将上层的请求封装成标准 Message，传给底层的 Ops 函数。

3. 设备层 / 客户端层 (Device/Client Layer)
定位： 最上层，代表板载的具体外设（如 SPI Flash、SPI 屏幕）。它关注的是“配置参数”和“业务数据”。

核心结构体： Device（设备句柄结构体）。

包含功能：

配置信息：当前设备的特有属性（如 片选引脚号、时钟频率、SPI 模式 CPOL/CPHA）。

绑定关系：关键点！ 这个结构体必须包含一个指针，指向它挂载的那个 Controller。

私有数据：指向该设备特定驱动数据的指针（如 Flash 的 ID、屏幕的分辨率）。

传递方式： 这是应用层持有的“句柄”。调用 API 时，必须传入 Device 指针，驱动框架通过它找到对应的 Controller 和配置。

*/