/**
 * @file Project_Hardware_Cfg.c
 * @brief 硬件抽象层(HAL)配置表 - V4.0 架构适配版
 */

#include "Project_Hardware_Cfg.h" // 包含 MAX_DMA_CHANNELS 等定义
#include "Project_Types.h"        // 包含所有结构体定义
#include "System_Config.h"        // 包含物理基准值 (BASE_VOLTAGE_x)
#include "myfilter.h"             // 用于引用滤波函数 (Filter_MedianAverage_Step等)

// ==============================================================================
// 0. 私有宏与辅助计算 (仅本文件可见)
// ==============================================================================

// PU计算辅助宏：基于 ADC 12位精度 (4095) 和 2.5V 基准
#define CALC_GAIN_PU(ratio, base)       ((2.5f / 4095.0f * (ratio)) / (base))
#define CALC_OFFSET_PU(v_off, ratio, base) (((v_off) * (ratio)) / (base))

// 滤波深度策略定义
#define FILTER_DEPTH_AVG   DMA_BLOCK_SIZE  // 策略：平滑 (8)
#define FILTER_DEPTH_FAST  1               // 策略：极速 (1)

// ==============================================================================
// 1. 基础硬件参数 (Basic Specs)
// ==============================================================================

const ConverterSpec G_Hardware_V1_0 = {
    .self_inductance = 46e-6f,
    .coupling_coeff  = -0.22f,
    .v_in_base       = BASE_VOLTAGE_1,
    .v_out_base      = BASE_VOLTAGE_2,
    .i_base          = BASE_CURRENT_1,
    .temp_base       = 100.0f,
    .vin_threshold   = 5.0f,
    .duty_max        = 0.88f,
    .duty_min        = 0.12f,
    .freq_max        = 400000,
    .freq_min        = 70000
};

const ADC_ModuleConfig G_ADC_Hardware_Config = {
    .base    = ADCA_BASE,
    .trigger = ADC_TRIGGER_EPWM2_SOCA,
    .intNum  = ADC_INT_NUMBER1,
    .prio    = ADC_PRI_ALL_ROUND_ROBIN
};

// ==============================================================================
// 2. PWM 桥臂配置 (PWM Legs)
// ==============================================================================
// ==============================================================================
// PWM 桥臂静态配置表 (存储于 Flash)
// ==============================================================================
const PWM_Leg G_PWM_Leg_Table[] = {
    // [0] Master Leg (EPWM2)
    {
        .base             = EPWM2_BASE,
        .pin_a_config     = GPIO_2_EPWM2_A,
        .pin_a_number     = 2,
        .pin_b_config     = GPIO_3_EPWM2_B,
        .pin_b_number     = 3,
        .is_inverted      = false,
        .deadband_red_ns  = 200,
        .deadband_fed_ns  = 200,
        .adc_trigger_en   = true,
        .sync_receive_en  = false,
        .sync_out_src     = EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO,
        .sync_src         = EPWM_SYNC_IN_PULSE_SRC_DISABLE,
        .phase_shift_deg  = 0.0f,
        .phase_direction  = EPWM_COUNT_MODE_UP_AFTER_SYNC,
        .current_duty     = 0.0f,
        .p_active_cmp_reg = NULL  // 初始为空，待运行时绑定
    },
    // [1] Slave Leg (EPWM7)
    {
        .base             = EPWM7_BASE,
        .pin_a_config     = GPIO_12_EPWM7_A,
        .pin_a_number     = 12,
        .pin_b_config     = GPIO_13_EPWM7_B,
        .pin_b_number     = 13,
        .is_inverted      = true,
        .deadband_red_ns  = 200,
        .deadband_fed_ns  = 200,
        .adc_trigger_en   = false,
        .sync_receive_en  = true,
        .sync_out_src     = 0,
        .sync_src         = EPWM_SYNC_IN_PULSE_SRC_SYNCOUT_EPWM2,
        .phase_shift_deg  = 180.0f,
        .phase_direction  = EPWM_COUNT_MODE_UP_AFTER_SYNC,
        .current_duty     = 0.0f,
        .p_active_cmp_reg = NULL  // 初始为空
    }
};

const uint16_t G_Total_Legs = sizeof(G_PWM_Leg_Table) / sizeof(PWM_Leg);
// ==============================================================================
// 3. 内存分配 (Memory Allocation)
// ==============================================================================

// ------------------------------------------------------------------
// [A] DMA 全局缓冲区 (核心)
// ------------------------------------------------------------------
#pragma DATA_SECTION(g_AdcRawBuffers, "ramgs0");
volatile uint16_t g_AdcRawBuffers[MAX_DMA_CHANNELS][DMA_BLOCK_SIZE];

// ------------------------------------------------------------------
// [B] 滤波器私有状态 (Private Filter State)
// ------------------------------------------------------------------
static uint16_t vin_fifo[DMA_BLOCK_SIZE]  = {0};
static uint16_t il1_fifo[DMA_BLOCK_SIZE]  = {0};
static uint16_t iP_fifo[DMA_BLOCK_SIZE]  = {0};
static uint16_t iL_fifo[DMA_BLOCK_SIZE]  = {0};
static uint16_t iout_fifo[DMA_BLOCK_SIZE] = {0};
static uint16_t vout_fifo[DMA_BLOCK_SIZE] = {0};

static MedianAvg_State vin_state  = { .fifo_ptr = vin_fifo,  .fifo_idx = 0 };
static MedianAvg_State il1_state  = { .fifo_ptr = il1_fifo,  .fifo_idx = 0 };
static MedianAvg_State iP_state  = { .fifo_ptr = iP_fifo,  .fifo_idx = 0 };
static MedianAvg_State iL_state  = { .fifo_ptr = iL_fifo,  .fifo_idx = 0 };
static MedianAvg_State iout_state = { .fifo_ptr = iout_fifo, .fifo_idx = 0 };
static MedianAvg_State vout_state = { .fifo_ptr = vout_fifo, .fifo_idx = 0 };

// ==============================================================================
// 4. 采样映射表 (Sensing Table - V4.0)
// ==============================================================================
const Sensing_Map G_Sensing_Table[] = {
    // [0] Vin: 平滑模式
    {
        .gpioNumber    = 238,
        .sampleWindow  = 20,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT0,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[0][0], // 绑定 DMA 行 0
        .target_pu_ptr = &g_Converter.pu.v_in,
        .gain_scaled   = CALC_GAIN_PU(161.0f, BASE_VOLTAGE_1),
        .offset_pu     = 0.0f,
        .filter_exec   = Filter_MedianAverage_Step,
        .var           = (void*)&vin_state,
        .channel       = ADC_CH_ADCIN10,
        .filter_depth  = FILTER_DEPTH_AVG
    },

    // [1] Iin+: 极速模式
    {
        .gpioNumber    = 240,
        .sampleWindow  = 30,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT1,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[1][0], // 绑定 DMA 行 1
        .target_pu_ptr = &g_Converter.pu.i_in_plus,
        .gain_scaled   = 1.0f,
        .offset_pu     = 0.0f,
        .filter_exec   = NULL,
        .var           = NULL,
        .channel       = ADC_CH_ADCIN9,
        .filter_depth  = FILTER_DEPTH_FAST
    },

    // [2] Iin-: 极速模式
    {
        .gpioNumber    = 230,
        .sampleWindow  = 30,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT2,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[2][0], // 绑定 DMA 行 2
        .target_pu_ptr = &g_Converter.pu.i_in_minus,
        .gain_scaled   = 1.0f,
        .offset_pu     = 0.0f,
        .filter_exec   = NULL,
        .var           = NULL,
        .channel       = ADC_CH_ADCIN4,
        .filter_depth  = FILTER_DEPTH_FAST
    },

    // [3] IL1: 平滑模式
    {
        .gpioNumber    = 244,
        .sampleWindow  = 25,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT3,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[3][0], // 绑定 DMA 行 3
        .target_pu_ptr = &g_Converter.pu.i_l1,
        .gain_scaled   = CALC_GAIN_PU(5.0f, BASE_CURRENT_1),
        .offset_pu     = CALC_OFFSET_PU(1.269f, 5.0f, BASE_CURRENT_1),
        .filter_exec   = NULL,
        .var           = NULL,
        .channel       = ADC_CH_ADCIN5,
        .filter_depth  = FILTER_DEPTH_AVG
    },

    // [4] Iout: 平滑模式
    {
        .gpioNumber    = 232,
        .sampleWindow  = 25,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT4,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[4][0], // 绑定 DMA 行 4
        .target_pu_ptr = &g_Converter.pu.i_out,
        .gain_scaled   = CALC_GAIN_PU(10.0f, BASE_CURRENT_1),
        .offset_pu     = CALC_OFFSET_PU(1.330f, 10.0f, BASE_CURRENT_1),
        .filter_exec   = NULL,
        .var           = NULL,
        .channel       = ADC_CH_ADCIN0,
        .filter_depth  = FILTER_DEPTH_AVG
    },

    // [5] Vout: 平滑模式
    {
        .gpioNumber    = 224,
        .sampleWindow  = 20,
        .adc_reg_src   = (volatile uint16_t*)&AdcaResultRegs.ADCRESULT5,
        .dma_buf_ptr   = (volatile uint16_t*)&g_AdcRawBuffers[5][0], // 绑定 DMA 行 5
        .target_pu_ptr = &g_Converter.pu.v_out,
        .gain_scaled   = CALC_GAIN_PU(109.0f, BASE_VOLTAGE_2),
        .offset_pu     = 0.0f,
        .filter_exec   = NULL,
        .var           = (void*)&vout_state,
        .channel       = ADC_CH_ADCIN2,
        .filter_depth  = FILTER_DEPTH_AVG
    }
};
const uint16_t G_Sensing_Num = sizeof(G_Sensing_Table) / sizeof(Sensing_Map);

// ==============================================================================
// 5. 系统顶层配置封装
// ==============================================================================

const ConverterConfig G_Default_System_Config_V1 = {
    .spec          = &G_Hardware_V1_0,
    .adc_hw        = &G_ADC_Hardware_Config,
    .sensing_table = G_Sensing_Table,
    .leg_table      = G_PWM_Leg_Table,
    .num_sensors   = sizeof(G_Sensing_Table) / sizeof(Sensing_Map),
    .total_legs    = sizeof(G_PWM_Leg_Table) / sizeof(PWM_Leg),
    .topology      = TOPOLOGY_BUCK
};
