#ifndef __MY_I2C_H
#define __MY_I2C_H

// #include "stm32f1xx.h"
#include "stm32f1xx_hal.h"
#include "usart.h"
#include "printf.h"

// 在HAL库中GPIOx GPIO_PINx都是使用了宏定义替换的了地址
#define SCL_PORT GPIOA // 只要找到本设备的GPIO地址即可，我使用HAL库自带
#define SCL_PIN GPIO_PIN_0
#define SDA_PORT GPIOA
#define SDA_PIN GPIO_PIN_2

// #define GPIO_PIN_SET SET_BIT
// #define GPIO_PIN_RESET RESET_BIT

// ===== 设备地址 =====
// 注: 使用默认地址时MPU6050 的AD0引脚接地，使用备用地址时MPU6050 的AD0引脚接高电平
#define MPU6050_ADDR_1 0x68 // 即MPU6050默认地址(高七位地址) 1101 000x
#define MPU6050_ADDR_2 0x69 // 即MPU6050备用地址(高七位地址) 1101 001x

// ===== 核心配置寄存器 =====
#define SMPRT_DIV 0x19    // 采样率分频器 (R/W)
#define CONFIG 0x1A       // DLPF配置 (R/W)
#define GYRO_CONFIG 0x1B  // 陀螺仪配置 (R/W)
#define ACCEL_CONFIG 0x1C // 加速度计配置 (R/W)
#define PWR_MGMT_1 0x6B   // 电源管理1 (R/W)

// ===== 数据读取寄存器 =====
#define ACCEL_XOUT_H 0x3B // 加速度X轴高字节 (R)
#define ACCEL_XOUT_L 0x3C // 加速度X轴低字节 (R)
#define ACCEL_YOUT_H 0x3D // 加速度Y轴高字节 (R)
#define ACCEL_YOUT_L 0x3E // 加速度Y轴低字节 (R)
#define ACCEL_ZOUT_H 0x3F // 加速度Z轴高字节 (R)
#define ACCEL_ZOUT_L 0x40 // 加速度Z轴低字节 (R)

#define GYRO_XOUT_H 0x43 // 陀螺仪X轴高字节 (R)
#define GYRO_XOUT_L 0x44 // 陀螺仪X轴低字节 (R)
#define GYRO_YOUT_H 0x45 // 陀螺仪Y轴高字节 (R)
#define GYRO_YOUT_L 0x46 // 陀螺仪Y轴低字节 (R)
#define GYRO_ZOUT_H 0x47 // 陀螺仪Z轴高字节 (R)
#define GYRO_ZOUT_L 0x48 // 陀螺仪Z轴低字节 (R)

// ===== 设备ID寄存器 =====
#define WHO_AM_I 0x75 // 设备ID寄存器 (R)

// ===== 配置寄存器 =====

// 电源管理1 (PWR_MGMT_1) 寄存器联合体
typedef union
{
    uint8_t byte;
    struct
    {
        // 时钟源选择
        // 000: 内部8MHz振荡器
        // 001: GYRO_x轴的PLL
        // 010: GYRO_y轴的PLL
        // 011: GYRO_z轴的PLL
        // 100: 外部32.768kHz晶振
        // 101: 外部19.2MHz晶振
        // 111: 停止时钟并复位
        uint8_t CLKSEL : 3;    // 时钟源选择
        uint8_t TEMP_DIS : 1;  // 温度传感器禁用
        uint8_t : 1;           // 保留位(匿名位)
        uint8_t CYCLE : 1;     // 循环模式
        uint8_t SLEEP : 1;     // 睡眠模式
        uint8_t DEV_RESET : 1; // 设备复位
    } bits;
} PWR_MGMT_1_Config_t;

// DLPF数字滤波器配置(CONFIG) 寄存器联合体
typedef union
{
    uint8_t byte;
    struct
    {
        uint8_t DLPF_CFG : 3;     // DLPF配置(详情请见操作MPU6050寄存器列表(md))
        uint8_t EXT_SYNC_SET : 3; // 外部同步设置(详情请见操作MPU6050寄存器列表(md))
        uint8_t RESERVED : 2;     // 保留位
    } bits;
} CONFIG_t;

// 加速度计配置 (ACCEL_CONFIG) 寄存器联合体
typedef union
{
    uint8_t byte;
    struct
    {
        // 下面这行代码等效于 uint8_t : 3; // 保留位
        uint8_t reserved1 : 3; // 保留位
        uint8_t FS_SEL : 2;    // 量程选择(00: ±2g, 01: ±4g, 10: ±8g, 11: ±16g)
        uint8_t reserved2 : 3; // 保留位
    } bits;

} ACCEL_Config_t;

// 陀螺仪配置 (GYRO_CONFIG) 寄存器联合体
typedef union
{
    uint8_t byte;
    struct
    {
        uint8_t reserved1 : 3; // 保留位
        uint8_t FS_SEL : 2;    // 量程选择(00: ±250°/s, 01: ±500°/s, 10: ±1000°/s, 11: ±2000°/s)
        uint8_t reserved2 : 3; // 保留位
    } bits;
} GYRO_Config_t;
// 联合体真的很迷人,同一块内存,不同的解释
// 对应不同的数据类型,有谁懂吗!!

// 延时函数
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);

// GPIO控制函数
void I2C_SCL_WH(void);
void I2C_SCL_WL(void);
void I2C_SDA_WH(void);
void I2C_SDA_WL(void);
uint8_t I2C_SDA_R(void);

// I2C基本操作
void I2C_Start(void);
void I2C_Stop(void);

// 数据收发
void I2C_SendByte(uint8_t T_data);
uint8_t I2C_ReceiveByte(void);
void I2C_SendACK(uint8_t ACKBit);
uint8_t I2C_ReceiveACK(void);

// 值得注意的是，MPU6050的地址(不是芯片寄存器地址，是MPU6050的I2C地址)
// 是0x68(也就是1101 000x)，高位的0x68(也就是1101 000x)，
// 但是在I2C中需要右移一位(函数中已经处理了)，变成0xD0

//  MPU6050专用写入函数
uint8_t MPU6050_WriteByte(uint8_t devAddr, uint8_t regAddr, uint8_t data);
uint8_t MPU6050_WriteBytes(uint8_t devAddr, uint8_t regAddr, uint8_t *data, uint8_t len);

// MPU6050专用读取函数
uint8_t MPU6050_ReadByte(uint8_t devAddr, uint8_t regAddr);
uint8_t MPU6050_ReadBytes(uint8_t devAddr, uint8_t regAddr, uint8_t *data_package, uint8_t len);

// 初始化MPU6050
uint8_t MPU6050_Init(void);
// 解析MPU6050采集的数据
uint8_t MPU6050_GetDataPackage(int16_t *accel_data, int16_t *gyro_data);
#endif
