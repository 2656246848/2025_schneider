#ifndef __MYFILTER_H__
#define __MYFILTER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

// 定义循环队列结构
#define QUEUE_SIZE 10 // 队列的大小
#define meansure_num 5 //5个测量量

#define QUEUE_SIZE2 3 // 队列的大小

extern volatile uint16_t *ap;

extern volatile uint16_t adcQueue0[QUEUE_SIZE];
extern volatile uint16_t adcQueue1[QUEUE_SIZE];
extern volatile uint16_t adcQueue2[QUEUE_SIZE];
extern volatile uint16_t adcQueue3[QUEUE_SIZE];
extern volatile uint16_t adcQueue4[QUEUE_SIZE];

void MedianValueAverageFiltering(uint16_t *adc_sample_add);
void addToQueue(uint16_t *adc_sample_add);
void calculateAverage(uint16_t *adc_sample_add);

void addToQueue2(float32_t Vset);
float32_t calculateAverage2(void);

extern volatile char front;//当队列第一次写满后，后面的循环中front总是在rear后面一位
extern volatile char rear;//写入位置索引

#ifdef __cplusplus
}
#endif

#endif
