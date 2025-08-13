int main()
{
    uint8_t ok = MPU6050_Init();
    my_printf(&huart1, "ok = %d\r\n", ok);

    int16_t accel_data[3] = {0};
    int16_t gyro_data[3] = {0};
    uint8_t raw_data[6] = {0};
    Delay_ms(100);
    // ok = MPU6050_GetDataPackage(accel_data, gyro_data);
    ok = MPU6050_ReadBytes(MPU6050_ADDR_1, ACCEL_XOUT_H, raw_data, 6);
    // ok = MPU6050_ReadBytes(MPU6050_ADDR_1, GYRO_XOUT_H, gyro_data, 6);

    // accel_data[4] = MPU6050_ReadByte(MPU6050_ADDR_1, ACCEL_ZOUT_H);
    // accel_data[5] = MPU6050_ReadByte(MPU6050_ADDR_1, ACCEL_ZOUT_L);

    my_printf(&huart1, "ok = 0x%02X\r\n", ok);
    for (uint8_t i = 0; i < 6; i++)
    {
        my_printf(&huart1, "raw_data[%d] = 0x%02X\r\n", i, raw_data[i]);
    }

    if (ok == 10)
    {
        my_printf(&huart1, "ac_z_H = 0x%02X, ac_z_L = 0x%02X\r\n", raw_data[4], raw_data[5]);
        int16_t ac_z = (int16_t)((raw_data[4] << 8) | raw_data[5]);
        my_printf(&huart1, "ac_z = %6d\r\n", ac_z);
    }
}