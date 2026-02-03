/**
 * @file BUCK_BOOST_Fuction.c
 * @brief 电源转换器核心业务逻辑实现
 * * 修改要点：
 * 1. 实现了标幺化（PU）与物理量（Phys）的双轨道数据更新。
 * 2. 引入了 Sensing_Map 自动化采样引擎，消除了对具体 ADC 寄存器的依赖。
 * 3. 实现了带斜坡升压（Soft-Start）的状态机逻辑。
 */

#include "BUCK_BOOST_Fuction.h"
#include <math.h>
// 必须包含定义了 DMA_BLOCK_SIZE (8) 和 MAX_DMA_CHANNELS (6) 的头文件
#include "Project_Hardware_Cfg.h"

// 1. 全局转换器对象定义 (内存分配)
PowerConverter g_Converter;

/*******************************************************************************
 * 1. 内部私有规则表 (隐藏在 .c 中，实现 OCP 原则)
 ******************************************************************************/
#pragma DATA_SECTION(g_DeadZoneTable, "controlVariables");
static const DeadZoneRule g_DeadZoneTable[] = {
    /* Buck 模式规则 (Uin, Uout, Pmin, Pmax, Deadtime, Izvs) */
    {400.0f, 75.0f,  450.0f, 700.0f, 280, 1.5f},
    {400.0f, 150.0f, 450.0f, 700.0f, 250, 1.4f},
    /* Boost 模式规则 */
    {75.0f,  400.0f, -30.0f, 700.0f, 280, 1.1f},
    {240.0f, 400.0f, 450.0f, 700.0f, 220, 1.2f}
};
static const uint16_t G_RuleTableSize = sizeof(g_DeadZoneTable) / sizeof(DeadZoneRule);

/*******************************************************************************
 * 2. 核心 API 实现
 ******************************************************************************/

/**
 * @brief 转换器初始化
 * @note 质变点：通过配置包注入(Dependency Injection)实现算法与硬件地址的解耦
 */
/* BUCK_BOOST_Fuction.c */
void Converter_Init(PowerConverter* p, const ConverterConfig* config) {
    if (p == NULL || config == NULL) return;

    // 1. 结构化拷贝配置指针 (直接“继承”配置包的档案)
    p->spec          = config->spec;
    p->sensing_table = config->sensing_table;
    p->pwm_legs      = config->pwm_legs;
    p->num_sensors   = config->num_sensors;
    p->total_legs    = config->total_legs;
    p->topology      = config->topology;

    // 从 Spec 拷贝基准到运行轨道
    p->base.v_in_max  = p->spec->v_in_base;
    p->base.v_out_max = p->spec->v_out_base;
    p->base.i_max     = p->spec->i_base;
    p->base.temp_max  = p->spec->temp_base;

    // 2. 状态机与使能复位
    p->state         = CONV_STATE_IDLE;
    p->system_enable = false;
    p->active_legs   = p->total_legs; // 默认全相开启

    // 3. 实时变量清零 (PU 轨道)
    p->pu.v_in = 0.0f;
    p->pu.v_out = 0.0f;

    // 4. PID 初始参数设置 (此处可根据 topology 选择不同的默认 PID 常数)
    p->ctrl.pid_enabled = false;
    p->ctrl.ramp_val_pu = 0.0f;

    // 注意：PID 的初始化可以进一步放在这里，或者从 config 里的 pid_params 拷贝
}


// ==============================================================================
// 0. 外部引用与宏定义
// ==============================================================================


/**
 * @brief 快速块平均算法 (Inline Helper)
 * @note  利用 DMA 填满的队列进行过采样平均。
 * 编译器开启 -O2 优化后，这个循环会被自动展开，效率极高。
 */
static inline uint16_t Math_DMABlock_Average(volatile uint16_t* buffer)
{
    uint32_t sum = 0;

    // 循环部分 (信任编译器优化)
    for(uint16_t i = 0; i < DMA_BLOCK_SIZE; i++)
    {
        sum += buffer[i];
    }

    // 核心优化：避免除法，也不需要手动维护 Shift 宏
    // 使用三目运算符，编译器会在编译阶段直接填入结果
    // 注意：这种写法仅在 DMA_BLOCK_SIZE 是编译期常量时有效
    #if DMA_BLOCK_SIZE == 8
        return (uint16_t)(sum >> 3);
    #elif DMA_BLOCK_SIZE == 4
        return (uint16_t)(sum >> 2);
    #elif DMA_BLOCK_SIZE == 2
        return (uint16_t)(sum >> 1);
    #elif DMA_BLOCK_SIZE == 16
        return (uint16_t)(sum >> 4);
    #else
        // 遇到非2的幂次，只能硬除 (比如 5, 6, 10)
        return (uint16_t)(sum / DMA_BLOCK_SIZE);
    #endif
}

/**
 * @brief 采样处理引擎 (执行于 RAM)
 * @details 职责：遍历采样表，执行插件化滤波，并完成从 ADC 原始值到标幺值 (PU) 的转换。
 * @param p 指向功率变换器主结构体的指针
 */
#pragma CODE_SECTION(Sensing_ProcessEngine, ".TI.ramfunc");

void Sensing_ProcessEngine(PowerConverter* p) {
    uint16_t i;
    uint16_t raw_val;

    // 鲁棒性检查
    if (p->sensing_table == NULL) return;

    for (i = 0; i < p->num_sensors; i++) {
        const Sensing_Map* cfg = &p->sensing_table[i];

        // =========================================================
        // 【V4.0 核心修复】使用自包含指针
        // =========================================================
        // 不再依赖 extern g_AdcRawBuffers[i][0] 的计算
        // 直接使用 Cfg.c 中编译期绑定好的物理地址
        volatile uint16_t* dma_buf = cfg->dma_buf_ptr;

        // 安全检查：如果该通道未绑定 DMA 内存 (比如未使用的通道)，跳过
        if (dma_buf == NULL) continue;

        // =========================================================
        // Step 1: 第一级 - 块级硬件过采样 (DMA Block Process)
        // =========================================================
        // 建议：即使是极速模式，取8点的平均值也比取第8个点更抗干扰，且相位延迟极小
        // 但这里保留你的策略逻辑供选择：

        if (cfg->filter_depth > 1)
        {
            // 策略 A: 平滑模式 (Average) -> Vout, Vin, IL
            // 使用之前定义的移位优化函数，将 8 个数据压缩为 1 个
            raw_val = Math_DMABlock_Average(dma_buf);
        }
        else
        {
            // 策略 B: 极速模式 (Last Value) -> Iin
            // 取最新鲜的一个数据。
            // 注意：确保 DMA_BLOCK_SIZE 宏定义可见
            raw_val = dma_buf[DMA_BLOCK_SIZE - 1];

            // 【专家建议】其实极速模式也可以用 Math_DMABlock_Average(dma_buf);
            // 因为 DMA 是在两个 ISR 之间均匀采样的，平均值能消除 PWM 开关噪声。
        }

        // =========================================================
        // Step 2: 第二级 - 软件滤波 (Software Filter)
        // =========================================================
        // 如果配置了滤波器函数指针 (不为 NULL)，且有状态变量
        if (cfg->filter_exec != NULL && cfg->var != NULL) {
            // 将第一级处理后的值喂给滤波器
            raw_val = cfg->filter_exec(cfg, cfg->var, raw_val);
        }

        // =========================================================
        // Step 3: 标幺化 (PU Conversion)
        // =========================================================
        if (cfg->target_pu_ptr != NULL) {
            // 计算实际物理值对应的 PU 值
            // 公式: y = x * k - b
            *cfg->target_pu_ptr = (float32_t)raw_val * cfg->gain_scaled - cfg->offset_pu;
        }
    }

    // 系统级后处理...
    p->pu.i_in = p->pu.i_in_plus - p->pu.i_in_minus;
}

/**
 * @brief 物理量还原与功率计算 (执行于 Background Loop)
 * @note 严谨逻辑：此函数不建议进入 100kHz 中断，建议 10ms~100ms 执行一次。
 */
void Converter_RefreshPhysicalValues(PowerConverter* p) {
    // 1. 物理量还原 (由 PU 空间回到 SI 国际单位空间)
    // 逻辑：Base 值应从初始化配置中读取，而非硬编码
    p->phys.v_in  = p->pu.v_in  * p->base.v_in_max;
    p->phys.v_out = p->pu.v_out * p->base.v_out_max;
    p->phys.i_in  = p->pu.i_in  * p->base.i_max;
    p->phys.i_l1  = p->pu.i_l1  * p->base.i_max;
    p->phys.i_out = p->pu.i_out * p->base.i_max;

    // 2. 功率计算 (P = V * I)
    p->phys.p_in  = p->phys.v_in  * p->phys.i_in;
    p->phys.p_out = p->phys.v_out * p->phys.i_out;

    // 3. 效率计算与限幅 (去伪存真)
    // 增加最小功率屏蔽位 (如 1.0W)，防止传感器失调导致的低功耗噪声计算
    if(p->phys.p_in > 1.0f) {
        float32_t eff_calc = (p->phys.p_out / p->phys.p_in) * 100.0f;

        // 逻辑纠错：效率在物理上不可能超过 100%，除非测量误差。
        // 此处应做饱和处理，防止 HMI 显示异常。
        if(eff_calc > 100.0f) eff_calc = 100.0f;
        if(eff_calc < 0.0f)   eff_calc = 0.0f;

        p->phys.efficiency = eff_calc;
    } else {
        p->phys.efficiency = 0.0f;
    }

    // 4. 温度还原 (假设 0.0~1.0 对应 0~100℃)
    p->phys.temp = p->pu.temp * 100.0f;
}

/**
 * @brief 查找匹配规则 (基于物理量进行逻辑匹配)
 */
const DeadZoneRule* Rules_FindMatch(float32_t uin, float32_t uout, float32_t power) {
    const float32_t voltage_tol = 5.0f;
    for (uint16_t i = 0; i < G_RuleTableSize; i++) {
        if (fabsf(g_DeadZoneTable[i].uin_target - uin) <= voltage_tol &&
            fabsf(g_DeadZoneTable[i].uout_target - uout) <= voltage_tol &&
            power >= g_DeadZoneTable[i].p_min &&
            power < g_DeadZoneTable[i].p_max) {
            return &g_DeadZoneTable[i];
        }
    }
    return NULL;
}

/**
 * @brief 状态机调度 (1ms 任务调用)
 */
void Converter_StateMachine(PowerConverter* p) {
    switch (p->state) {
        case CONV_STATE_IDLE:
            p->ctrl.pid_enabled = false;
            p->ctrl.ramp_val_pu = 0.0f;
            if (p->system_enable) p->state = CONV_STATE_PRE_CHARGE;
            break;

        case CONV_STATE_PRE_CHARGE:
            // 预检查：输入电压是否达到 Spec 要求
            if (p->phys.v_in >= p->spec->vin_threshold) {
                // 从当前输出电压点开始软启动，消除冲击电流
                p->ctrl.ramp_val_pu = p->pu.v_out;
                p->state = CONV_STATE_SOFT_START;
            }
            break;

        case CONV_STATE_SOFT_START:
            p->ctrl.pid_enabled = true;
            // 目标斜坡上升：每 1ms 增加 0.001 PU (启动速度可调)
            if (p->ctrl.ramp_val_pu < p->ctrl.target_v_pu) {
                p->ctrl.ramp_val_pu += 0.001f;
            } else {
                p->state = CONV_STATE_RUNNING;
            }
            break;

        case CONV_STATE_RUNNING:
            p->ctrl.ramp_val_pu = p->ctrl.target_v_pu; // 锁定目标
            if (!p->system_enable) p->state = CONV_STATE_SHUTDOWN;
            break;

        case CONV_STATE_FAULT:
            p->ctrl.pid_enabled = false;
            p->ctrl.duty = 0.0f;
            // 需外部人工复位
            break;

        default:
            p->state = CONV_STATE_IDLE;
            break;
    }
}

/**
 * @brief 核心控制环路 (50us ISR 调用)
 */
void Converter_ControlLoop(PowerConverter* p) {

}
