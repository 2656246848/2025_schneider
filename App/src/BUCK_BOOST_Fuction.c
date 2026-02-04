/**
 * @file BUCK_BOOST_Fuction.c
 * @brief 业务逻辑实现层 (Generic Implementation)
 * @note 适配 V4.0 架构：
 * 1. 彻底移除硬件参数，通过指针注入实现 OCP。
 * 2. 查表逻辑算法化，不依赖具体数据。
 */

#include "BUCK_BOOST_Fuction.h"
#include "System_Config.h"
#include "Project_Hardware_Cfg.h"
#include "myfilter.h"
#include "mypwm.h"
#include "PID.h"
#include <math.h>


// ==============================================================================
// 1. 全局对象定义
// ==============================================================================
PowerConverter g_Converter;

// ==============================================================================
// 2. 核心算法 API 实现
// ==============================================================================

/**
 * @brief 转换器初始化
 */
/**
 * @brief 转换器全局初始化 (RAM 对象填充)
 * @param p 转换器实例指针 (存于 RAM)
 * @param config 静态配置包指针 (存于 Flash)
 */
/**
 * @brief 转换器全局初始化 (V4.4 架构对齐版)
 */
void Converter_Init(PowerConverter* p, const ConverterConfig* config) {
    uint16_t i;

    // 1. 基础合法性检查
    if (p == NULL || config == NULL) return;

    // 2. 内存清零 (打牢地基：消除随机脏数据)
    memset(p, 0, sizeof(PowerConverter));

    // 3. 绑定只读配置指针 (注入)
    p->spec          = config->spec;
    p->sensing_table = config->sensing_table;
    p->num_sensors   = config->num_sensors;
    p->total_legs    = (config->total_legs > 2) ? 2 : config->total_legs;

    // 注入控制层配置
    p->ctrl.rule_table = config->rule_table;
    p->ctrl.num_rules  = config->num_rules;
    p->ctrl.topology   = config->topology;

    // 4. 【核心地基】执行硬件配置拷贝 (Flash -> RAM)
    // 解决 #145-D 报错，允许在 HAL_PWM_InitLeg 中修改 p_active_cmp_reg
    for(i = 0; i < p->total_legs; i++) {
        // 从 Flash 的 leg_table 拷贝到 RAM 的 pwm_legs 数组
        p->pwm_legs[i] = config->leg_table[i];

        // 显式初始化运行时指针为 NULL，防止误指向
        p->pwm_legs[i].p_active_cmp_reg = NULL;
    }

    // 5. 初始化标幺化分母 (Base Scales)
    if (p->spec != NULL) {
        p->base.v_in_max  = p->spec->v_in_base;
        p->base.v_out_max = p->spec->v_out_base;
        p->base.i_max     = p->spec->i_base;
        p->base.temp_max  = p->spec->temp_base;
    }

    // 6. 状态机与保护标志复位
    p->state         = CONV_STATE_IDLE;
    p->last_state    = CONV_STATE_IDLE;
    p->system_enable = false;
    p->fault_flag    = false;

    // 7. 环路控制变量初值
    p->ctrl.pid_enabled = false;
    p->ctrl.ramp_val_pu = 0.0f;
    p->ctrl.duty_pu     = 0.0f;
    p->ctrl.target_v_pu = 0.0f;

    // 8. 初始化 PID 对象
    // 假设 PIDConstants 已经在某处定义 (P, I, D)
    PIDConstants v_loop_params = {0.2f, 0.005f, 0.0f};

    // 初始化电压环 (注意：名称已改为 v_loop)
    // 需要确保 PID_W_Init 内部会将 feedforward 清零
    PID_W_Init(&p->ctrl.v_loop_legacy, &v_loop_params, 0.0f);

    // 设置 PID 输出限幅 (从 Spec 读取)
    if (p->spec != NULL) {
        p->ctrl.v_loop_legacy.OUT_MAX = p->spec->duty_max;
        p->ctrl.v_loop_legacy.OUT_MIN = p->spec->duty_min;
    }
}

/**
 * @brief 查找匹配规则 (通用算法)
 * @note 现在的逻辑：从对象持有的规则表中动态查找，不再依赖全局数组。
 */
const DeadZoneRule* Rules_FindMatch(PowerConverter* p, float32_t uin, float32_t uout, float32_t power) {
    // 假设数据已经通过 Cfg 注入到 p->ctrl.rule_table 中

    const float32_t voltage_tol = 5.0f;
    if (p->ctrl.rule_table == NULL) return NULL;

    for (uint16_t i = 0; i < p->ctrl.num_rules; i++) {
        const DeadZoneRule* r = &p->ctrl.rule_table[i];
        if (fabsf(r->uin_target - uin) <= voltage_tol &&
            fabsf(r->uout_target - uout) <= voltage_tol &&
            power >= r->p_min && power < r->p_max) {
            return r;
        }
    }
    return NULL;
}

/**
 * @brief 采样处理引擎 (V4.0 核心)
 */
#pragma CODE_SECTION(Sensing_ProcessEngine, ".TI.ramfunc");
void Sensing_ProcessEngine(PowerConverter* p) {
    uint16_t i;
    if (p->sensing_table == NULL) return;

    for (i = 0; i < p->num_sensors; i++) {
        const Sensing_Map* cfg = &p->sensing_table[i];
        volatile uint16_t* dma_buf = cfg->dma_buf_ptr;

        if (dma_buf == NULL) continue;

        uint16_t raw_val;
        // Step 1: 块级过采样 (8 -> 1)
        if (cfg->filter_depth > 1) {
            raw_val = Math_DMABlock_Average(dma_buf);
        } else {
            raw_val = dma_buf[DMA_BLOCK_SIZE - 1];
        }

        // Step 2: 软件滤波插件
        if (cfg->filter_exec != NULL && cfg->var != NULL) {
            raw_val = cfg->filter_exec(cfg, cfg->var, raw_val);
        }

        // Step 3: 标幺化 (PU Update)
        if (cfg->target_pu_ptr != NULL) {
            *cfg->target_pu_ptr = (float32_t)raw_val * cfg->gain_scaled - cfg->offset_pu;
        }
    }
    p->pu.i_in = p->pu.i_in_plus - p->pu.i_in_minus;
}

/**
 * @brief 状态机调度 (1ms 任务)
 * 职责：处理状态切换瞬间的硬件配置（Entry Action）及持续性的逻辑更新
 */
void Converter_StateMachine(PowerConverter* p) {
    // 检测是否发生了状态切换 (Entry Action 触发信号)
    bool is_entry = (p->state != p->last_state);

    switch (p->state) {
        case CONV_STATE_IDLE:
            if (is_entry) {
                // --- Entry Action: 进入待机，拔掉硬件插销 ---
                HAL_PWM_DisableOutputs(p);
                p->ctrl.pid_enabled = false;
                p->ctrl.ramp_val_pu = 0.0f;
            }
            if (p->system_enable) p->state = CONV_STATE_PRE_CHARGE;
            break;

        case CONV_STATE_PRE_CHARGE:
            if (p->phys.v_in >= p->spec->vin_threshold) {
                p->ctrl.ramp_val_pu = p->pu.v_out; // 从当前电压平滑启动
                p->state = CONV_STATE_SOFT_START;
            }
            if (!p->system_enable) p->state = CONV_STATE_IDLE;
            break;

        case CONV_STATE_SOFT_START:
            if (is_entry) {
                // --- Entry Action: 启动瞬间，清除硬件封锁，插回插销 ---
                HAL_PWM_EnableOutputs(p);
                p->ctrl.pid_enabled = true;
            }
            // --- During Action: 持续斜坡补偿 ---
            if (p->ctrl.ramp_val_pu < p->ctrl.target_v_pu) {
                p->ctrl.ramp_val_pu += 0.001f;
            } else {
                p->state = CONV_STATE_RUNNING;
            }
            if (!p->system_enable) p->state = CONV_STATE_SHUTDOWN;
            break;

        case CONV_STATE_RUNNING:
            if (is_entry) {
                // --- Entry Action: 进入稳态，可能需要切换 PID 参数 ---
            }
            p->ctrl.ramp_val_pu = p->ctrl.target_v_pu;
            if (!p->system_enable) p->state = CONV_STATE_SHUTDOWN;
            break;

        case CONV_STATE_SHUTDOWN:
            if (is_entry) {
                // --- Entry Action: 关机瞬间，立即封锁硬件 ---
                HAL_PWM_DisableOutputs(p);
                p->ctrl.pid_enabled = false;
            }
            p->state = CONV_STATE_IDLE;
            break;

        case CONV_STATE_FAULT:
            if (is_entry) {
                // --- Entry Action: 故障发生，最高优先级硬件封锁 ---
                HAL_PWM_DisableOutputs(p);
                p->ctrl.pid_enabled = false;
                p->ctrl.duty_pu = 0.0f;
            }
            if (p->system_enable == false && p->fault_flag == false) {
                p->state = CONV_STATE_IDLE;
            }
            break;
    }

    // 更新状态记录，供下个周期对比
    p->last_state = p->state;
}

/**
 * @brief 核心控制环路 (50us ISR 调用)
 * 职责：纯粹的数学运算和硬件寄存器更新
 */
#pragma CODE_SECTION(Converter_ControlLoop, ".TI.ramfunc");
void Converter_ControlLoop(PowerConverter* p) {

    // 1. 安全守卫：非运行状态，软件层面确保 Duty 为 0
    // 硬件层面已由状态机通过 TripZone 封锁，此处是双重保险
    if (p->state != CONV_STATE_RUNNING && p->state != CONV_STATE_SOFT_START) {
        p->ctrl.duty_pu = 0.0f;
        return;
    }

    // 2. 核心数学计算 (计算频率高，逻辑尽量简单)
    if (p->ctrl.pid_enabled) {
        float32_t target = p->ctrl.ramp_val_pu;
        float32_t error = target - p->pu.v_out;

        // 增量式或位置式 PID 更新 duty_pu
        p->ctrl.duty_pu += (error * 0.1f);
    } else {
        p->ctrl.duty_pu = p->ctrl.debug_duty_pu;
    }

    // 3. 限幅逻辑
    if (p->ctrl.duty_pu > p->spec->duty_max) p->ctrl.duty_pu = p->spec->duty_max;
    if (p->ctrl.duty_pu < p->spec->duty_min) p->ctrl.duty_pu = p->spec->duty_min;

    // 4. 寄存器更新：将标幺化 Duty 转换为物理 CMP 计数值
    uint16_t cmp_val = (uint16_t)(p->ctrl.duty_pu * (float32_t)SYS_PWM_PRD_TICKS);

    // 仅更新寄存器，不涉及 EALLOW 耗时配置
    EPWM_setCounterCompareValue(p->pwm_legs[0].base, EPWM_COUNTER_COMPARE_A, cmp_val);
}

/**
 * @brief 物理量还原 (100ms 任务)
 */
void Converter_RefreshPhysicalValues(PowerConverter* p) {
    p->phys.v_in  = FROM_PU(p->pu.v_in,  p->base.v_in_max);
    p->phys.v_out = FROM_PU(p->pu.v_out, p->base.v_out_max);
    p->phys.i_in  = FROM_PU(p->pu.i_in,  p->base.i_max);
    p->phys.i_out = FROM_PU(p->pu.i_out, p->base.i_max);
    p->phys.i_l1  = FROM_PU(p->pu.i_l1,  p->base.i_max);

    p->phys.p_in  = p->phys.v_in * p->phys.i_in;
    p->phys.p_out = p->phys.v_out * p->phys.i_out;

    if (p->phys.p_in > 5.0f) {
        float32_t eff = (p->phys.p_out / p->phys.p_in) * 100.0f;
        p->phys.efficiency = (eff > 100.0f) ? 100.0f : eff;
    } else {
        p->phys.efficiency = 0.0f;
    }
    p->phys.temp = FROM_PU(p->pu.temp, p->base.temp_max);
}
