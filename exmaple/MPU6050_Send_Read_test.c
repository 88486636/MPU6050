int main()
{
    Delay_ms(50);
    uint8_t ID = MPU6050_ReadByte(0x68, 0x75);
    my_printf(&huart1, "ID = 0x%02X\r\n", ID);

    uint8_t mode = MPU6050_ReadByte(0x68, 0x6B);
    my_printf(&huart1, "mode = 0x%02X\r\n", mode);

    mode = MPU6050_WriteByte(0x68, 0x6B, 0x00); // 唤醒MPU6050
    my_printf(&huart1, "set mode result = 0x%02X\r\n", mode);

    // 写入数据操作
    uint8_t write_result = MPU6050_WriteByte(0x68, 0x1B, 0x10);
    // 检查写入结果
    if (write_result != 0)
    {
        my_printf(&huart1, "MPU6050_WriteByte failed\r\n");
    }
    else
    {
        my_printf(&huart1, "MPU6050_WriteByte success\r\n");
    }

    // 读取数据操作
    uint8_t read_result = MPU6050_ReadByte(0x68, 0x1B);

    if (read_result == 0xFF)
    {
        my_printf(&huart1, "MPU6050_ReadByte failed\r\n");
    }
    else
    {
        my_printf(&huart1, "MPU6050_ReadByte success, data = 0x%02X\r\n", read_result);
    }
}