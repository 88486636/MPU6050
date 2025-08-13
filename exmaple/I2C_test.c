int main()
{
    // µãÃû²âÊÔ´úÂë

    uint8_t ack = 30;
    my_printf(&huart1, "hello\r\n");
    my_printf(&huart1, "ack = %d\r\n", ack);

    I2C_Start();
    I2C_SendByte(0xD4);
    ack = I2C_ReceiveACK();
    I2C_Stop();
    my_printf(&huart1, "ack=%d\r\n", ack);
}