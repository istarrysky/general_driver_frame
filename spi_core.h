#ifndef _SPI_CORE_H
#define _SPI_CORE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* =======================================
 * 数据结构定义
 * ======================================= */

// 前置声明，防止循环引用
struct spi_controller;
struct spi_device;

/**
 * @brief SPI 传输消息包
 * 这是数据在各层之间流动的载体
 */
struct spi_transfer {
    const void *tx_buf;     // 发送缓冲区指针 (只读)
    void *rx_buf;           // 接收缓冲区指针
    size_t len;             // 数据长度 (字节)
    
    // 可以在此扩展：delay_usecs, speed_hz 等
};

/**
 * @brief SPI 控制器底层操作接口 (Ops)
 * 相当于 C++ 中的虚函数表，由底层驱动填充
 */
struct spi_controller_ops {
    // 硬件初始化
    int (*init)(struct spi_controller *ctrl);
    // 核心传输函数：底层硬件如何把 bits 发出去
    int (*transfer_one_message)(struct spi_controller *ctrl, struct spi_device *dev, struct spi_transfer *xfer);
    // 片选控制：硬件如何拉高/拉低 CS 引脚
    void (*set_cs)(struct spi_controller *ctrl, uint8_t cs_pin, bool active);
};

/**
 * @brief SPI 控制器对象
 * 代表一个物理的 SPI 端口 (如 SPI1, SPI2)
 */
struct spi_controller {
    int bus_num;                       // 总线编号
    const struct spi_controller_ops *ops; // 指向底层操作函数的指针
    void *priv_data;                   // 控制器私有数据
};

/**
 * @brief SPI 设备对象
 * 代表挂载在 SPI 总线上的一个具体芯片 (如 Flash, Sensor)
 */
struct spi_device {
    struct spi_controller *controller; // 【关键】指回它所属的控制器
    uint8_t chip_select;               // 该设备的片选号
    uint32_t max_speed_hz;             // 设备最大速率
    char name[32];                     // 设备名称
};

/* =======================================
 * 核心层 API (提供给上层驱动调用)
 * ======================================= */

// 创建/注册一个 SPI 设备
struct spi_device *spi_new_device(struct spi_controller *ctrl, const char *name, uint8_t cs_pin);

// 发起一次同步传输 (阻塞直到完成)
int spi_sync_transfer(struct spi_device *dev, struct spi_transfer *xfer);

#endif // _SPI_CORE_H