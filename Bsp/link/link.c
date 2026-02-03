#include "link.h"
#include "Uart.h"
#include "string.h"

#pragma DATA_SECTION(tx_buf, "ramgs0")
#pragma DATA_SECTION(rx_buf, "ramgs0")
#pragma DATA_SECTION(rx_data_cnt, "ramgs0")

// 用户配置
//
#define FRAME_HEAD      0x5B
#define SCI_FRAME_LEN   7

bool SCI_State = true;
bool rx_err = false;

uint16_t tx_buf[SCI_FRAME_LEN] = {FRAME_HEAD, 2, 3, 4, 5, 6, 7};
uint16_t Sci_send_data_len = SCI_FRAME_LEN;

uint16_t rx_buf[SCI_FRAME_LEN];
uint16_t rx_data_cnt = 0;

float32_t Data_tx= 0.0f;
uint16_t  Data_rx = 0;

uint16_t crc1, crc2;

//#define PHYSICAL_MIN  (-2.5f)
//#define PHYSICAL_MAX  (+2.5f)
#define PHYSICAL_MIN  (0.0f)
#define PHYSICAL_MAX  (+600.0f)

static inline uint16_t float_to_u16(float v)
{
    if (v <= PHYSICAL_MIN) return 0u;
    if (v >= PHYSICAL_MAX) return 0xFFFFu;
    const float r = (v - PHYSICAL_MIN) / (PHYSICAL_MAX - PHYSICAL_MIN);
    return (uint16_t)lroundf(r * 65535.0f);
}
static inline float u16_to_float(uint16_t r)
{
    const float ratio = (float)r / 65535.0f;
    return ratio * (PHYSICAL_MAX - PHYSICAL_MIN) + PHYSICAL_MIN;
}

/* -------- CRC-16/Modbus -------- */
static inline uint16_t crc16_modbus(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFu;
    while (len--)
    {
        uint8_t i = 0;
        crc ^= *data++;
        for (i = 0; i < 8; ++i)
            crc = (crc & 1u) ? (crc >> 1) ^ 0xA001u : crc >> 1;
    }
    return crc;
}

/* 把 rx_buf 左移，使帧头位于 0 号下标 */
static void reorder_rx_buf(void)
{
    uint16_t head_idx = 0;
    while (head_idx < SCI_FRAME_LEN && rx_buf[head_idx] != FRAME_HEAD)
        head_idx++;

    if (head_idx == 0 || head_idx == SCI_FRAME_LEN) return;

    uint8_t tmp[SCI_FRAME_LEN];
    memcpy(tmp, rx_buf, head_idx);

    memmove(rx_buf,
            &rx_buf[head_idx],
            (SCI_FRAME_LEN - head_idx) * sizeof(uint16_t));

    memcpy(&rx_buf[SCI_FRAME_LEN - head_idx],
           tmp,
           head_idx * sizeof(uint16_t));
}


//接收函数
void SCI_RECEIVE(void)
{
        /* ========= 接收 ========= */
        if (SciaRegs.SCIFFRX.bit.RXFFST)
        {
            while (SciaRegs.SCIFFRX.bit.RXFFST)
            {
                if (rx_data_cnt >= SCI_FRAME_LEN) rx_data_cnt = 0;
                rx_buf[rx_data_cnt] = SCI_readCharNonBlocking(mySCI0_BASE);
                rx_data_cnt++;
            }
            rx_err = true;//接收错误
            reorder_rx_buf();                           // 帧头左移
            if(rx_buf[0] == FRAME_HEAD)//帧头检验
            {
                /* —— CRC 只对 Io_H+Io_L 两个字节 —— */
                crc2 = crc16_modbus((uint8_t *)&rx_buf[1], 2);
                if (((crc2 >> 8) == rx_buf[3]) && ((crc2 & 0xFF) == rx_buf[4]))
                {
                    uint16_t raw = ((uint16_t)rx_buf[1] << 8) | rx_buf[2];
                    Data_tx= u16_to_float(raw);              // 解析电流
                    rx_err = false;//接收正常
                }
            }
        }
        else
        {
            rx_err = true;//接收错误
            SCI_clearInterruptStatus(mySCI0_BASE, SCI_INT_RXERR);
        }
}

//发送函数
void SCI_SEND(void)
{
        /* ========= 发送 ========= */
        if (Sci_send_data_len != 0)
        {
            uint16_t t_Data = float_to_u16(MySys.Cal_P);

            tx_buf[1] = t_Data >> 8;     // 高字节
            tx_buf[2] = t_Data & 0xFF;   // 低字节

            crc1 = crc16_modbus((uint8_t *)&tx_buf[1], 2);
            tx_buf[3] = crc1 >> 8;
            tx_buf[4] = crc1 & 0xFF;

            /* 等待上一帧完全发完 */
            while (SCI_getTxFIFOStatus(mySCI0_BASE) != SCI_FIFO_TX0) { }
            while ((HWREGH(mySCI0_BASE + SCI_O_CTL2) & SCI_CTL2_TXEMPTY) == 0U) { }

            SCI_writeCharArray(mySCI0_BASE, tx_buf, Sci_send_data_len);
        }
}

void SCI_FSM(void)//串口状态机
{
    if(SCI_State)//发送
    {
        SCI_SEND();
        SCI_State = false;
    }
    else//接收
    {
        SCI_RECEIVE();
        MySys.I_rx  = Data_rx;
        SCI_State = true;
    }
}
