#include "my_I2c.h"

// 毫秒级延时函数
void Delay_ms(uint32_t ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < ms)
    {
        // 等待
    }
}

// 微秒级延时函数（近似值，基于循环计数）
void Delay_us(uint32_t us)
{
    // 72MHz下，每个循环约1/72us（实际需要校准）
    us *= 80;
    while (us--)
    {
        __NOP(); // 空操作指令
    }
}

// I2C时钟线(SCL)置高函数
void I2C_SCL_WH(void)
{
    SCL_PORT->BSRR = SCL_PIN;
    Delay_us(1);
}

// I2C时钟线(SCL)置低函数
void I2C_SCL_WL(void)
{
    SCL_PORT->BSRR = ((uint32_t)SCL_PIN << 16u);
    Delay_us(1);
}

// I2C数据线(SDA)置高函数
void I2C_SDA_WH(void)
{
    SDA_PORT->BSRR = SDA_PIN;
    Delay_us(1);
}

// I2C数据线(SDA)置低函数
void I2C_SDA_WL(void)
{
    SDA_PORT->BSRR = (uint32_t)SDA_PIN << 16u;
    Delay_us(1);
}
uint8_t I2C_SDA_R(void)
{
    return ((SDA_PORT->IDR & SDA_PIN) ? 1 : 0);
    Delay_us(1);
}

void I2C_Start(void)
{
    // 先拉高SDA，兼容重复起始条件
    I2C_SDA_WH();
    I2C_SCL_WH(); // 然后拉高SCL
    // I2C_SDA_WH(); // 害怕从机乘机拉低SDA
    Delay_us(2); // 保持一段时间
    I2C_SDA_WL();
    Delay_us(2); // 保持一段时间
    I2C_SCL_WL();
}

void I2C_Stop(void)
{
    I2C_SDA_WL(); // 先拉低SDA
    I2C_SCL_WH(); // 然后拉高SCL
    Delay_us(2);  // 保持一段时间
    I2C_SDA_WH(); // 最后拉高SDA，完成停止条件
    Delay_us(3);
}

void I2C_SendByte(uint8_t T_data)
{
    // 准备阶段
    uint8_t byte = 0;
    I2C_SCL_WL(); // 先拉低SCL, 准备写入数据
    Delay_us(3);

    for (uint8_t i = 0; i < 8; i++)
    {
        byte = 0x80 >> i;
        if (T_data & byte) // 高位先行，按位与取出1
        {
            I2C_SDA_WH();
        }
        else
        {
            I2C_SDA_WL();
        }
        Delay_us(2); // 保持一段时间

        I2C_SCL_WH();
        I2C_SCL_WL();
    }
    // 主机释放SDA
    I2C_SDA_WH();
}

uint8_t I2C_ReceiveByte(void)
{
    // 准备阶段
    uint8_t i, R_data = 0x00;
    I2C_SCL_WL(); // 先拉低SCL，准备读取数据
    I2C_SDA_WH(); // 拉高SDA,主机释放SDA,准备读取数据

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_WH(); // 拉高SCL，读取数据
        if (I2C_SDA_R())
        {
            R_data |= (0x80 >> i);
        }
        I2C_SCL_WL(); // 拉低SCL，准备再次读取数据
    }

    return R_data;
}

// 发送应答
void I2C_SendACK(uint8_t ACKBit) // 本质上就是写1位(Byte)的数据
{
    I2C_SCL_WL();
    Delay_us(2);
    if (ACKBit) // ACKBit为0表示应答，1表示非应答
    {
        I2C_SDA_WH();
    }
    else
    {
        I2C_SDA_WL();
    }
    Delay_us(2);
    I2C_SCL_WH();
    I2C_SCL_WL();
}

// 接收应答
uint8_t I2C_ReceiveACK(void)
{
    // 准备阶段
    uint8_t ACKBit;
    I2C_SCL_WL(); // 先拉低SCL，准备读取数据
    I2C_SDA_WH(); // 拉高SDA,主机释放SDA,准备读取数据
    Delay_us(2);

    I2C_SCL_WH(); // 拉高SCL，读取数据
    Delay_us(2);  // 保持一段时间
    ACKBit = I2C_SDA_R();

    I2C_SCL_WL(); // 拉低SCL

    return ACKBit; // 0: 成功, 1: 失败
}

// MPU6050单字节写入函数
uint8_t MPU6050_WriteByte(uint8_t devAddr, uint8_t regAddr, uint8_t data)
{
    uint8_t res = 0;
    I2C_Start(); // 起始条件

    // 发送设备地址+写(0)
    // I2C_SendByte(0x68 << 1); // 7位地址左移1位，最低位为0表示写
    I2C_SendByte((devAddr << 1) | 0x00); // 7位地址左移1位，最低位为0表示写
    res = I2C_ReceiveACK();              // 等待ACK
    if (res)
        goto end; // 如果ACK失败则退出

    // 发送寄存器地址
    I2C_SendByte(regAddr);
    res = I2C_ReceiveACK();
    if (res)
        goto end;

    // 发送数据
    I2C_SendByte(data);
    res = I2C_ReceiveACK();

    I2C_Stop(); // 停止条件
    return res; // 返回最后ACK状态

end:
{
    I2C_Stop();  // 停止条件
    return 0xFE; // 返回0xFE表示失败
}

    // end:
    //     I2C_Stop(); // 停止条件
    //     return res; // 返回最后ACK状态
}

// MPU6050多字节连续写入函数
uint8_t MPU6050_WriteBytes(uint8_t devAddr, uint8_t regAddr, uint8_t *data, uint8_t len)
{
    uint8_t res = 0;
    I2C_Start(); // 起始条件

    // 发送设备地址+写(0)
    // I2C_SendByte(0x68 << 1); // 7位地址左移1位，最低位为0表示写
    I2C_SendByte((devAddr << 1) | 0x00); // 7位地址左移1位，最低位为0表示写
    res = I2C_ReceiveACK();              // 等待ACK
    if (res)
        goto end; // 如果ACK失败则退出

    // 发送起始寄存器地址
    I2C_SendByte(regAddr);
    res = I2C_ReceiveACK();
    if (res)
        goto end;

    // 连续写入数据
    for (uint8_t i = 0; i < len; i++)
    {
        I2C_SendByte(data[i]);
        res = I2C_ReceiveACK();
        if (res)
        {
            res = 5 + i; // 记录最后一次ACK失败的位置,但是需要减去偏移5
            break;       // 如果某次ACK失败则终止
        }
    }

    // end:
    //     I2C_Stop(); // 停止条件
    //     return res; // 返回最后ACK状态

    I2C_Stop(); // 停止条件
    return res; // 返回最后ACK状态

end:
{
    I2C_Stop();  // 停止条件
    return 0xFE; // 返回0xFE表示失败
}
}

uint8_t MPU6050_ReadByte(uint8_t devAddr, uint8_t regAddr)
{
    uint8_t res = 0;
    uint8_t data = 0;

    I2C_Start(); // 起始条件

    I2C_SendByte((devAddr << 1) | 0x00); // 发送设备地址+写(0)
    res = I2C_ReceiveACK();              // 等待ACK
    if (res)
        goto end;

    // 发送寄存器地址(我对这存在疑问，因为有些寄存器是只读的)
    I2C_SendByte(regAddr); //?先做一个标记
    // 真相了，原来这个确实没问题，发送地址又不是数据，没有影响啊！
    res = I2C_ReceiveACK();
    if (res)
    {
        goto end;
    }

    // 数据手册上的，只读数据准备工作完成
    I2C_Start(); // 起始条件

    I2C_SendByte((devAddr << 1) | 0x01); // 发送设备地址+读(1)
    res = I2C_ReceiveACK();
    if (res)
        goto end;

    data = I2C_ReceiveByte();
    I2C_SendACK(1); // 发送非应答

    I2C_Stop(); // 停止条件
    Delay_us(2);

    return data; // 返回读取到的数据
end:
{
    I2C_Stop();  // 停止条件
    return 0xFE; // 返回0xFE表示失败
}
}

uint8_t MPU6050_ReadBytes(uint8_t devAddr, uint8_t regAddr, uint8_t *data_package, uint8_t len)
{
    uint8_t res = 0;

    I2C_Start(); // 起始条件

    I2C_SendByte((devAddr << 1) | 0x00); // 发送设备地址+写(0)
    res = I2C_ReceiveACK();              // 等待ACK
    if (res)
        goto end;

    // 发送寄存器地址
    I2C_SendByte(regAddr);
    res = I2C_ReceiveACK();
    if (res)
        goto end;

    // 数据手册上的，读数据准备工作完成
    I2C_Start(); // 起始条件

    I2C_SendByte((devAddr << 1) | 0x01); // 发送设备地址+读(1)
    res = I2C_ReceiveACK();
    if (res)
        goto end;

    for (uint8_t i = 0; i < len; i++)
    {
        data_package[i] = I2C_ReceiveByte(); // 接收数据
        if (i == len - 1)
            I2C_SendACK(1); // 发送非应答
        else
            I2C_SendACK(0); // 发送应答

        res = 5 + i; // 记录最后一次ACK失败的位置,但是需要减去偏移5
    }

    I2C_Stop(); // 停止条件
    return res; // 返回最后ACK状态

end:
{
    I2C_Stop();  // 停止条件
    return 0xFE; // 返回0xFE表示失败
}
}

// 自定义MPU6050寄存器初始化
uint8_t MPU6050_Init(void)
{
    Delay_ms(50); // 等待设备稳定

    // 读取MPU6050 ID寄存器
    // 确定通信正常
    uint8_t ID = MPU6050_ReadByte(MPU6050_ADDR_1, WHO_AM_I);
    my_printf(&huart1, "MPU6050 ID = 0x%02X\r\n", ID);

    uint8_t pwr_check = MPU6050_ReadByte(MPU6050_ADDR_1, PWR_MGMT_1);
    my_printf(&huart1, "before PWR_MGMT_1 = 0x%02X\r\n", pwr_check);

    // 唤醒MPU6050
    PWR_MGMT_1_Config_t pwr_cfg = {0};
    pwr_cfg.bits.CLKSEL = 1;    // 使用GYRO_x轴的PLL作为时钟源
    pwr_cfg.bits.TEMP_DIS = 1;  // 禁用温度
    pwr_cfg.bits.CYCLE = 0;     // 禁用循环模式
    pwr_cfg.bits.SLEEP = 0;     // 唤醒
    pwr_cfg.bits.DEV_RESET = 0; // 不复位设备

    // 下面注释生动形象地表现了我的无知
    //  pwr_cfg.byte = 0xB9; // 其实有两种可能0xB9 0xA9(我猜前者)

    uint8_t ack = MPU6050_WriteByte(MPU6050_ADDR_1, PWR_MGMT_1, pwr_cfg.byte);
    if (ack)
        goto error;

    pwr_check = MPU6050_ReadByte(MPU6050_ADDR_1, PWR_MGMT_1);
    my_printf(&huart1, "PWR_MGMT_1 = 0x%02X\r\n", pwr_check);

    ACCEL_Config_t accel_cfg;
    accel_cfg.bits.FS_SEL = 1; // +-4g 到时候读数要注意,这是有符号数

    GYRO_Config_t gyro_cfg;
    gyro_cfg.bits.FS_SEL = 1; // +-500°/s 到时候读数要注意,这是有符号数

    MPU6050_WriteByte(MPU6050_ADDR_1, SMPRT_DIV, 0x07); // 设置采样分频
    MPU6050_WriteByte(MPU6050_ADDR_1, ACCEL_CONFIG, accel_cfg.byte);
    MPU6050_WriteByte(MPU6050_ADDR_1, GYRO_CONFIG, gyro_cfg.byte);

    return 5;

error:
{
    my_printf(&huart1, "error: %02X\r\n", ack); // 打印错误信息
    return ack;                                 // 返回错误码
}
};

// 读取MPU6050测量的数据
uint8_t MPU6050_GetDataPackage(int16_t *accel_data, int16_t *gyro_data)
{
    static uint8_t mode = 0;         // 用于确定加速度计，陀螺仪的量程
    static uint16_t accel_scale = 0; // 加速度计量程
    static uint16_t gyro_scale = 0;  // 陀螺仪量程

    uint8_t raw_AccelData[6] = {0}; // 6字节加速度计数据
    uint8_t raw_GyroData[6] = {0};  // 6字节陀螺仪数据

    int16_t *accel_ptr = accel_data;
    int16_t *gyro_ptr = gyro_data;

    if (mode)             // 确保这不是第一次进入
        goto scale_ready; // 跳转到scale_ready标签处

    // 加速度计量程
    mode = MPU6050_ReadByte(MPU6050_ADDR_1, ACCEL_CONFIG);
    mode >>= 3;   // 右移3位，获取FS_SEL位
    mode &= 0x03; // 只保留2位,虽然感觉有点多余

    // 使用查表法
    const uint16_t accel_scale_table[4] = {14, 13, 12, 11}; // 由于表格数据都是2的倍数，直接使用2的次数
    accel_scale = accel_scale_table[mode];

    // 陀螺仪量程
    mode = MPU6050_ReadByte(MPU6050_ADDR_1, GYRO_CONFIG);
    mode >>= 3;   // 右移3位，获取FS_SEL位
    mode &= 0x03; // 只保留2位,虽然感觉有点多余

    // 使用查表法
    // 到时候可以使用定点数加速
    // const float gyro_scale_table[4] = {131, 65.5, 32.8, 16.4}; // 陀螺仪量程表
    const uint16_t gyro_scale_table[4] = {131, 66, 33, 16}; // 陀螺仪量程表
    gyro_scale = gyro_scale_table[mode];

scale_ready:

    // 读取加速度计和陀螺仪数据
    MPU6050_ReadBytes(MPU6050_ADDR_1, ACCEL_XOUT_H, raw_AccelData, 6);
    MPU6050_ReadBytes(MPU6050_ADDR_1, GYRO_XOUT_H, raw_GyroData, 6);

    // 解析加速度计数据和陀螺仪数据
    for (uint8_t i = 0; i < 3; i++)
    {
        *accel_ptr = (int16_t)((raw_AccelData[i * 2] << 8) | raw_AccelData[i * 2 + 1]);
        *gyro_ptr = (int16_t)((raw_GyroData[i * 2] << 8) | raw_GyroData[i * 2 + 1]);

        // 将数据转换为实际测量值
        // 暂时不处理,没有浮点数,精度不高,容易发生截断,
        // 而且平时测试也不会有什么太大的数据
        // 导致打印基本上都是0或1,也看不出什么东西
        // 这次又花了我几小时时间,就因为这点破事
        // 但是数据类型确实是需要注意的,感觉掌握了存储和数据类型,就掌握了编程
        // 还有一件事
        // 感觉IIC看起来对时间要求严苛,但实操起来感觉还比较宽松.
        // *accel_ptr = *accel_ptr >> (accel_scale);
        // *gyro_ptr = *gyro_ptr / gyro_scale;

        accel_ptr++;
        gyro_ptr++;
    } // 如果需要更高精度的测量，可以使用定点数，浮点数
      // 也可以增加滤波算法，如卡尔曼滤波，互补滤波等

    return 5; // 返回5表示成功
}