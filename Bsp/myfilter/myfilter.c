#include "myfilter.h"
#include "madc.h"

#pragma DATA_SECTION(adcQueue0, "ramgs0")
#pragma DATA_SECTION(adcQueue1, "ramgs0")
#pragma DATA_SECTION(adcQueue2, "ramgs0")
#pragma DATA_SECTION(adcQueue3, "ramgs0")
#pragma DATA_SECTION(adcQueue4, "ramgs0")

volatile uint16_t *ap = myADCResult;
volatile uint16_t adcQueue0[QUEUE_SIZE];
volatile uint16_t adcQueue1[QUEUE_SIZE];
volatile uint16_t adcQueue2[QUEUE_SIZE];
volatile uint16_t adcQueue3[QUEUE_SIZE];
volatile uint16_t adcQueue4[QUEUE_SIZE];
float32_t V_droopQueue[QUEUE_SIZE2];//下垂环输出电压设定值
float32_t V_droopQueue_mean = 0.0f;//队列平均值

volatile uint32_t sum[meansure_num]= {0,0,0,0,0};
uint16_t min_v[meansure_num] = {4095, 4095, 4095, 4095, 4095};
uint16_t max_v[meansure_num] = {0,0,0,0,0};          // 默认 0 即可
volatile char front = 0;//当队列第一次写满后，后面的循环中front总是在rear后面一位
volatile char rear = 0;//写入位置索引

volatile char front2 = 0;//当队列第一次写满后，后面的循环中front总是在rear后面一位
volatile char rear2 = 0;//写入位置索引

// 将新的ADC样本添加到队列中
void addToQueue(uint16_t *adc_sample_add) {
    adcQueue0[rear] = *adc_sample_add;
    adcQueue1[rear] = *(adc_sample_add+1);
    adcQueue2[rear] = *(adc_sample_add+2);
    adcQueue3[rear] = *(adc_sample_add+3);
    adcQueue4[rear] = *(adc_sample_add+4);
    rear = (rear + 1) % QUEUE_SIZE; // 更新队列索引
    if (rear == front) {
        front = (front + 1) % QUEUE_SIZE;  // 如果队列满，更新队列头部索引
    }
}

// 计算队列中样本的平均值
void calculateAverage(uint16_t *adc_sample_add) {
#ifdef USE_DMA
    uint8_t  i = 0;                // 用无符号
    while (i != QUEUE_SIZE) {

        /* --- 第 0 通道 --- */
        uint16_t v = adcQueue0[i];
        sum[0] += v;
        if (v < min_v[0]) min_v[0] = v;
        if (v > max_v[0]) max_v[0] = v;

        /* --- 第 1 通道 --- */
        v = adcQueue1[i];
        sum[1] += v;
        if (v < min_v[1]) min_v[1] = v;
        if (v > max_v[1]) max_v[1] = v;

        /* --- 第 2 通道 --- */
        v = adcQueue2[i];
        sum[2] += v;
        if (v < min_v[2]) min_v[2] = v;
        if (v > max_v[2]) max_v[2] = v;

        /* --- 第 3 通道 --- */
        v = adcQueue3[i];
        sum[3] += v;
        if (v < min_v[3]) min_v[3] = v;
        if (v > max_v[3]) max_v[3] = v;

        /* --- 第 4 通道 --- */
        v = adcQueue4[i];
        sum[4] += v;
        if (v < min_v[4]) min_v[4] = v;
        if (v > max_v[4]) max_v[4] = v;

        i++;
    }

    /* 去掉最大值和最小值求均值 */
    for (i = 0; i < meansure_num; i++) {
        uint32_t adj_sum = sum[i] - min_v[i] - max_v[i];
        ap[i] = (uint16_t)(adj_sum / (QUEUE_SIZE - 2U));   // -2: 去掉了两项
        sum[i] = 0;                                        // 复位，方便下次调用
        min_v[i] = 4095;                                   // 复位
        max_v[i] = 0;
    }
#endif
#ifndef USE_DMA
    char count = 0;
    char i = front;
    int j = 0;
    // 遍历队列并计算总和
    while (i != rear) {
        sum[0]+= adcQueue0[i];
        sum[1]+= adcQueue1[i];
        sum[2]+= adcQueue2[i];
        sum[3]+= adcQueue3[i];
        sum[4]+= adcQueue4[i];
        count++;
        i = (i + 1) % QUEUE_SIZE;
    }
    if (count > 0) {
        for (j = 0; j < meansure_num; j++) {
            ap[j] = sum[j] / count;
        }
    }
    else {
        for (j = 0; j < meansure_num; j++) {
            ap[j] = adc_sample_add[j];
        }
    }
    for (j = 0; j < meansure_num; j++) {
            sum[j] = 0;
    }
#endif
}

////adc采样滤波器
void MedianValueAverageFiltering(uint16_t *adc_sample_add)
{
    addToQueue(adc_sample_add);
    calculateAverage(adc_sample_add);

}



/*下垂电压滤波器*/
// 将新的ADC样本添加到队列中
void addToQueue2(float32_t Vset) {
    V_droopQueue[rear2] = Vset;
    rear2 = (rear2 + 1) % QUEUE_SIZE2; // 更新队列索引
    if (rear2 == front2) {
        front2 = (front2 + 1) % QUEUE_SIZE2;  // 如果队列满，更新队列头部索引
    }
}
// 计算队列中样本的平均值
float32_t calculateAverage2(void) {

    char count = 0;
    char i = front2;
    float32_t sum = 0.0f;
    // 遍历队列并计算总和
    while (i != rear2) {
        sum+= V_droopQueue[i];
        count++;
        i = (i + 1) % QUEUE_SIZE2;
    }
    if (count > 0) {
        V_droopQueue_mean = sum / count;
    }
    else//队列为空
    {

    }
    return V_droopQueue_mean;
}

////下垂电压设定值滤波器
float32_t Vset_Filtering(float32_t Vset)
{
    addToQueue2(Vset);
    return (calculateAverage2());
}
