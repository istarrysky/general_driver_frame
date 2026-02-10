#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spi_core.h"

/* * API: 创建一个新的 SPI 设备实例
 * 在 Linux 中这通常由 Device Tree 解析而来，这里我们手动创建
 */
struct spi_device *spi_new_device(struct spi_controller *ctrl, const char *name, uint8_t cs_pin)
{
    if (!ctrl) return NULL;

    struct spi_device *dev = (struct spi_device *)malloc(sizeof(struct spi_device));
    if (!dev) return NULL;

    // 建立绑定关系
    dev->controller = ctrl;
    dev->chip_select = cs_pin;
    strncpy(dev->name, name, 31);
    
    printf("[CORE] 新设备已注册: %s (挂载于 Bus %d, CS %d)\n", 
           dev->name, ctrl->bus_num, dev->chip_select);
    
    return dev;
}

/*
 * API: 同步传输函数
 * 这是框架的核心逻辑：CS拉低 -> 传数据 -> CS拉高
 */
int spi_sync_transfer(struct spi_device *dev, struct spi_transfer *xfer)
{
    if (!dev || !dev->controller || !xfer) return -1;

    struct spi_controller *ctrl = dev->controller;
    
    printf("[CORE] 开始处理传输请求 -> 设备: %s\n", dev->name);

    // 1. 框架层通用逻辑：激活片选 (Active Low usually)
    if (ctrl->ops->set_cs) {
        ctrl->ops->set_cs(ctrl, dev->chip_select, true); // true 代表选中
    }

    // 2. 调用底层特定硬件的传输函数
    int ret = ctrl->ops->transfer_one_message(ctrl, dev, xfer);

    // 3. 框架层通用逻辑：取消片选
    if (ctrl->ops->set_cs) {
        ctrl->ops->set_cs(ctrl, dev->chip_select, false); // false 代表取消
    }

    printf("[CORE] 传输结束\n");
    return ret;
}