# 使用 gcc 编译所有 .c 文件，输出为 driver_demo
gcc -o driver_demo main.c spi_core.c spi_controller_mock.c -I.
./driver_demo