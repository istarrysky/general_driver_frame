#include <stdio.h>
#include <stdlib.h>
#include "spi_core.h"

/* =======================================
 * 硬件模拟实现 (HAL)
 * ======================================= */

// 模拟：片选引脚控制
static void mock_spi_set_cs(struct spi_controller *ctrl, uint8_t cs_pin, bool active)
{
    // 模拟 GPIO 操作
    printf("    [HW-Driver] GPIO操作: 拉%s CS引脚 [%d]\n", 
           active ? "低(选中)" : "高(释放)", cs_pin);
}

// 模拟：硬件发送数据
static int mock_spi_transfer(struct spi_controller *ctrl, struct spi_device *dev, struct spi_transfer *xfer)
{
    const uint8_t *tx = (const uint8_t *)xfer->tx_buf;
    uint8_t *rx = (uint8_t *)xfer->rx_buf;

    printf("    [HW-Driver] 硬件正在搬运 %lu 字节数据...\n", xfer->len);
    
    // 模拟硬件 FIFO 操作
    printf("    [HW-Driver] MOSI(发送): ");
    for (size_t i = 0; i < xfer->len; i++) {
        uint8_t val = tx ? tx[i] : 0x00; // 如果tx为空，通常发 dummy 0x00
        printf("%02X ", val);
        
        // 模拟硬件回环 (Loopback)：为了演示，我们假设 MISO 读回来的数据就是发送的数据 + 1
        if (rx) {
            rx[i] = val + 1; 
        }
    }
    printf("\n");
    
    return 0; // 0 表示成功
}

// 模拟：控制器初始化
static int mock_spi_init(struct spi_controller *ctrl)
{
    printf("    [HW-Driver] 启用 SPI 控制器时钟... 寄存器复位完成。\n");
    return 0;
}

/* =======================================
 * 定义操作函数集 (V-Table)
 * ======================================= */
static const struct spi_controller_ops mock_ops = {
    .init = mock_spi_init,
    .transfer_one_message = mock_spi_transfer,
    .set_cs = mock_spi_set_cs,
};

/*
 * 导出函数：用于系统启动时创建这个控制器
 */
struct spi_controller *create_mock_controller(int bus_id)
{
    struct spi_controller *ctrl = (struct spi_controller *)malloc(sizeof(struct spi_controller));
    if (!ctrl) return NULL;

    ctrl->bus_num = bus_id;
    ctrl->ops = &mock_ops; // 【关键】将通用接口指向具体实现
    ctrl->priv_data = NULL;

    // 调用一下硬件初始化
    if (ctrl->ops->init) {
        ctrl->ops->init(ctrl);
    }

    return ctrl;
}