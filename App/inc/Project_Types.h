/**
 * @file Project_Types.h
 * @brief 系统通用类型定义层 (Infrastructure Layer)
 * @note 严禁在本文件定义变量，仅包含结构体与枚举。
 */

#ifndef PROJECT_TYPES_H_
#define PROJECT_TYPES_H_

#include "f28002x_device.h"
#include "driverlib.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ==============================================================================
 * 1. 前向声明 (Forward Declarations)
 * ============================================================================== */
typedef struct _PowerConverter PowerConverter;
typedef struct _tag_Sensing_Map Sensing_Map;

/* ==============================================================================
 * 2. 系统枚举 (Enums)
 * ============================================================================== */
typedef enum {
    TOPOLOGY_BUCK = 0, TOPOLOGY_BOOST = 1, TOPOLOGY_BUCK_BOOST = 2, TOPOLOGY_PASSTHROUGH = 3
} ConverterTopology;

typedef enum {
    CONV_STATE_IDLE = 0, CONV_STATE_PRE_CHARGE = 1, CONV_STATE_SOFT_START = 2,
    CONV_STATE_RUNNING = 3, CONV_STATE_FAULT = 4, CONV_STATE_SHUTDOWN = 5
} ConverterState;

typedef enum { MODE_CV = 0, MODE_CC = 1, MODE_CP = 2 } WorkMode;
typedef enum { MOD_PWM_CCM = 0, MOD_BURST_MODE = 1, MOD_SYNC_RECT = 2 } ModulationMode;
typedef enum { CTRL_OPEN_LOOP = 0, CTRL_CLOSED_LOOP = 1 } ControlStrategy;

/* ==============================================================================
 * 3. 核心算法结构体
 * ============================================================================== */
typedef struct { float32_t P; float32_t I; float32_t D; } PIDConstants;

typedef struct {
    float32_t sv; float32_t sv_droop; float32_t pv;
    float32_t Kp; float32_t Ki; float32_t Kd;
    float32_t EK; float32_t Last_EK; float32_t SEK;
    float32_t OUT; float32_t Last_OUT;
    float32_t OUT_MAX; float32_t OUT_MIN;
    float32_t feedforward;      // 【回归】前馈支持
    float32_t Derivate_Last;    // 【回归】解决图片中 Derivate_Last 报错
} PID_W;

typedef uint16_t (*FilterFunc)(const Sensing_Map* cfg, void* var, uint16_t raw);
typedef ConverterState (*StateFunc)(PowerConverter* p);
typedef float32_t (*ControllerCalcFunc)(void* handle, float32_t ref, float32_t fdb);
typedef void (*ControllerResetFunc)(void* handle);

/* ==============================================================================
 * 4. 采样与数据总线 (规范化成员)
 * ============================================================================== */

// 4.1 物理值总线 (Telemetry)
typedef struct {
    float32_t v_in, v_out;
    float32_t i_in, i_in_plus, i_in_minus; // 【回归】解决图片中电流报错
    float32_t i_out, i_l1, i_l2;           // 支持交错并联
    float32_t p_in, p_out;                 // 【回归】解决图片中功率报错
    float32_t efficiency, temp;            // 【回归】解决图片中效率报错
} PhysicalValues;

// 4.2 标幺值总线 (Control Feedback)
typedef struct {
    float32_t v_in, v_out, i_in, i_in_plus, i_in_minus, i_out, i_l1, i_l2, temp;
} PerUnitValues;

/* ==============================================================================
 * 5. 硬件抽象结构体 (HAL)
 * ============================================================================== */

typedef struct {
    uint32_t base; ADC_Trigger trigger; ADC_IntNumber intNum; ADC_PriorityMode prio;
} ADC_ModuleConfig;

struct _tag_Sensing_Map {
    uint16_t gpioNumber; uint16_t sampleWindow;
    volatile uint16_t* adc_reg_src; volatile uint16_t* dma_buf_ptr;
    float32_t* target_pu_ptr; float32_t gain_scaled; float32_t offset_pu;
    FilterFunc filter_exec; void* var; // 【回归】滤波引擎成员
    ADC_Channel channel; uint16_t filter_depth;
};

typedef struct {
    uint32_t base; uint32_t pin_a_config; uint32_t pin_a_number; uint32_t pin_b_config; uint32_t pin_b_number;
    bool is_inverted; uint16_t deadband_red_ns; uint16_t deadband_fed_ns; uint16_t db_mode;
    bool adc_trigger_en; bool sync_receive_en; uint16_t sync_out_src;
    EPWM_SyncInPulseSource sync_src; float32_t phase_shift_deg; EPWM_SyncCountMode phase_direction;
    float32_t current_duty; // 【回归】单桥臂占空比监测
    volatile uint16_t* p_active_cmp_reg; // 【地基核心】运行时动态寄存器指针
} PWM_Leg;

typedef struct {
    float32_t self_inductance, coupling_coeff;
    float32_t v_in_base, v_out_base, i_base, temp_base;
    float32_t vin_threshold, duty_max, duty_min;
    uint32_t freq_max, freq_min;
} ConverterSpec;

typedef struct {
    float32_t uin_target, uout_target, p_min, p_max, i_zvs; uint16_t t_dead;
} DeadZoneRule;

typedef struct { void* handle; ControllerCalcFunc calc; ControllerResetFunc reset; } Control_Interface;

/* ==============================================================================
 * 6. 系统顶层对象 (God Object)
 * ============================================================================== */

// 6.1 初始化配置包 (注入模型)
typedef struct {
    const ConverterSpec* spec;
    const ADC_ModuleConfig* adc_hw;      // 【回归】解决图片中 adc_hw 报错
    const Sensing_Map* sensing_table;
    const PWM_Leg* leg_table;            // Flash 原始配置表
    const DeadZoneRule* rule_table;
    uint16_t num_sensors, total_legs, num_rules;
    ConverterTopology topology;
} ConverterConfig;

// 6.2 转换器运行时实例 (存于 RAM)
struct _PowerConverter {
    const ConverterSpec* spec;
    const Sensing_Map* sensing_table;
    uint16_t             num_sensors;

    volatile ConverterState state;
    volatile ConverterState last_state;  // 检测状态切换
    StateFunc               current_state_func;

    WorkMode      mode;
    bool          system_enable, fault_flag;
    uint16_t      total_legs, active_legs;

    PhysicalValues phys;                 // 物理量总线
    PerUnitValues  pu;                   // 标幺值总线

    struct {
        float32_t v_in_max, v_out_max, i_max, temp_max;
    } base;                              // 基准轨道

    struct {
        ConverterTopology topology;
        ModulationMode    mod_mode;
        ControlStrategy   ctrl_strategy;
        PID_W             v_loop_legacy; // 保持原有名称
        PID_W             i_loop_legacy;
        float32_t         target_v_pu, ramp_val_pu, duty_pu, debug_duty_pu, freq_hz;
        uint16_t          deadtime_red, deadtime_fed;
        bool              pid_enabled, enable_dual_bridge;
        const DeadZoneRule* rule_table;
        uint16_t            num_rules;
    } ctrl;                              // 控制域

    PWM_Leg  pwm_legs[2];                // 【关键】RAM 副本，支持指针写入
};

/* ==============================================================================
 * 7. 调度器
 * ============================================================================== */
typedef struct {
    volatile uint16_t Tick_50us : 1;
    volatile uint16_t Tick_500us : 1;
    volatile uint16_t Tick_1ms : 1;
    volatile uint16_t Tick_5ms : 1;
    volatile uint16_t Tick_100ms : 1;
    volatile uint16_t reserved : 11;
} TaskEvents;

typedef struct { TaskEvents Event; } TaskScheduler;

#ifdef __cplusplus
}
#endif
#endif
