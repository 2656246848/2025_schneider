/**
 * @file BUCK_BOOST_Fuction.h
 * @brief 电源转换器核心业务逻辑层 - 工业级解耦架构
 * * 核心设计哲学：
 * 1. 物理量归一化：内部计算采用标幺值 (PU)，屏蔽硬件量程差异。
 * 2. 硬件抽象化：通过 Sensing_Map 和 PWM_Leg 实现逻辑与寄存器的二次解耦。
 * 3. 状态机控制：严格按照 FSM 调度，确保电源启动与关机的时序安全。
 */

#ifndef BUCK_BOOST_FUCTION_H
#define BUCK_BOOST_FUCTION_H

#ifdef __cplusplus
extern "C" {
#endif


// --- 物理量转标幺值宏 ---
#define TO_PU(val, base)        ((val) / (base))
#define FROM_PU(pu, base)       ((pu) * (base))

// --- 标幺化基准值 (Base Values) ---
// 这些值通常略大于系统的硬件极限值，确保 PU 值永远不会溢出 1.0
#define BASE_VOLTAGE_1            400.0f           // 一次侧电压基准值 400V (对应 PU=1.0)
#define BASE_VOLTAGE_2            75.0f           // 二次侧电压基准值 75V (对应 PU=1.0)
#define BASE_CURRENT_1            1.5f           // 电流基准值 20A (对应 PU=1.0)
#define BASE_POWER              (BASE_VOLTAGE_1 * BASE_CURRENT_1)          // 功率基准值 500W (对应 PU=1.0)

/*==============================================================================
 * 1. 外部依赖 (Dependencies)
 *============================================================================*/
#include "main.h"
#include "PID.h"
//#include "mypwm.h"
#include "System_Config.h" // 必须包含此文件以获取 BASE_VOLTAGE 等基准值

/*==============================================================================
 * 2. 基础枚举定义 (Enums) - 必须放在结构体之前
 *============================================================================*/

/** @brief 拓扑模式 */
typedef enum {
    TOPOLOGY_BUCK = 0,
    TOPOLOGY_BOOST = 1,
} ConverterTopology;

/** @brief 运行状态机 */
/** @brief 运行状态机 - 增加 CONV_ 前缀以防止命名冲突 */
typedef enum {
    CONV_STATE_IDLE = 0,         // 待机
    CONV_STATE_PRE_CHARGE = 1,   // 预充电
    CONV_STATE_SOFT_START = 2,   // 软启动
    CONV_STATE_RUNNING = 3,      // 运行
    CONV_STATE_FAULT = 4,        // 故障
    CONV_STATE_SHUTDOWN = 5      // 关机
} ConverterState;

/** @brief 控制模式 */
typedef enum {
    MODE_CV = 0,            // 恒压 (Constant Voltage)
    MODE_CC = 1,            // 恒流 (Constant Current)
    MODE_CP = 2             // 恒功率 (Constant Power)
} WorkMode;

/*==============================================================================
 * 3. 硬件映射与辅助结构体 (Abstraction Structs)
 *============================================================================*/

/** @brief 硬件规格参数 (物理属性) */
typedef struct {
    // --- 1. 物理特性参数 ---
    float32_t self_inductance;
    float32_t coupling_coeff;

    // --- 2. 标幺化基准 (Normalization Base) ---
    float32_t v_in_base;   // 1.0 pu 对应的输入电压 (V)
    float32_t v_out_base;  // 1.0 pu 对应的输出电压 (V)
    float32_t i_base;      // 1.0 pu 对应的电流 (A)
    float32_t temp_base;   // 1.0 pu 对应的温度 (℃)

    // --- 3. 运行限幅与阈值 ---
    float32_t vin_threshold;
    float32_t duty_max;
    float32_t duty_min;
    uint32_t  freq_max;
    uint32_t  freq_min;
} ConverterSpec;

/** @brief 桥臂硬件对象 - 整合了所有硬件配置与运行时状态 */
typedef struct {
    // --- 硬件映射 (Static) ---
    uint32_t           base;             // ePWM 基地址 (如 myEPWM2_BASE)

    // --- 新增引脚配置数据 ---
    uint32_t pin_a_config;  // 例如 GPIO_2_EPWM2_A
    uint32_t pin_a_number;  // 例如 2
    uint32_t pin_b_config;  // 例如 GPIO_3_EPWM2_B
    uint32_t pin_b_number;  // 例如 3

    // --- 硬件配置 (Config) ---
    bool               is_inverted;      // 逻辑极性是否反转
    uint16_t           deadband_red_ns;  // 上升沿死区目标 (ns)
    uint16_t           deadband_fed_ns;  // 下降沿死区目标 (ns)
    uint16_t           db_mode;          // 死区模式 (如 AHC)
    bool               adc_trigger_en;   // <--- 核心：必须在这里补上！

    // --- 同步链配置 ---
    bool               sync_receive_en;  // 是否接收 Slave 同步
    uint16_t           sync_out_src;     // Master 同步输出源 (位掩码)
    float32_t          phase_shift_deg;  // 相位偏移角度 (0-360)
    EPWM_SyncCountMode phase_direction;  // 同步后计数方向
    // 【新增】指定该模块的同步输入源
    // 对于 Master，此项可填 EPWM_SYNC_IN_PULSE_SRC_DISABLE
    // 对于 Slave，此项填 EPWM_SYNC_IN_PULSE_SRC_SYNCOUT_EPWMx
    EPWM_SyncInPulseSource sync_src;

    // --- 运行时状态 (Runtime) ---
    float32_t          current_duty;     // 该桥臂当前实时占空比 (0.0-1.0)
} PWM_Leg;

/** @brief 动态死区与控制规则 (用于高级策略查询) */
typedef struct {
    float32_t uin_target;
    float32_t uout_target;
    float32_t p_min;
    float32_t p_max;
    uint16_t  t_dead;
    float32_t i_zvs;
} DeadZoneRule;


/**
 * @brief 采样映射对象 (PU 空间版)
 * 职责：定义单通道从寄存器到标幺化变量的映射系数
 */
/**
 * @brief ADC 模块级全局配置 (SPOT)
 */
typedef struct {
    uint32_t        base;      // 如 ADCA_BASE
    ADC_Trigger     trigger;   // 修改：从 ADC_TriggerSource 改为 ADC_Trigger
    ADC_IntNumber   intNum;    // 修改：从 ADC_InterruptNumber 改为 ADC_IntNumber
    ADC_PriorityMode prio;     // 修改：从 uint32_t 改为 ADC_PriorityMode
} ADC_ModuleConfig;


/* * 这里的 _tag_Sensing_Map 是结构体标签，Sensing_Map 是类型别名。
 * 这种写法完美解决了"在结构体内部的函数指针里引用结构体自己"的问题。
 */
typedef struct _tag_Sensing_Map {

    uint16_t gpioNumber;
    uint16_t sampleWindow;

    // [1] 源地址：ADC 结果寄存器 (volatile 保护数据，指针本身const)
    volatile uint16_t* adc_reg_src;

    // [2] 目标地址：DMA 缓冲区 (指向 RAMGS 中的数组行)
    volatile uint16_t* dma_buf_ptr;

    float32_t* target_pu_ptr;

    float32_t  gain_scaled;
    float32_t  offset_pu;

    // [3] 函数指针：注意这里使用的是 "struct _tag_Sensing_Map*"
    // 或者，如果你已经在上面 typedef 了，有些编译器允许直接用 Sensing_Map*
    // 但为了 100% 兼容性，建议在内部使用 "struct 标签名*"
    uint16_t (*filter_exec)(const struct _tag_Sensing_Map* cfg, void* var, uint16_t raw);

    void* var;
    ADC_Channel channel;
    uint16_t    filter_depth;

} Sensing_Map;

typedef struct {
    // --- 1. 静态配置索引 (指向 Project_Hardware_Cfg.c) ---
    const ConverterSpec* spec;         // 包含硬件限幅与物理基准
    const Sensing_Map* sensing_table;
    const PWM_Leg* pwm_legs;
    uint16_t             num_sensors;
    uint16_t             total_legs;

    // --- 2. 运行状态 ---
    ConverterTopology    topology;
    ConverterState       state;
    WorkMode             mode;
    uint16_t             active_legs;
    bool                 system_enable;

    // --- 3. 基准轨道 (Normalization Bridge) ---
    // 职责：作为 pu 与 phys 之间的换算比例。在 Init 时从 spec 拷贝而来。
    struct {
        float32_t v_in_max;   // 1.0 pu 对应的输入电压 (V)
        float32_t v_out_max;  // 1.0 pu 对应的输出电压 (V)
        float32_t i_max;      // 1.0 pu 对应的电流 (A)
        float32_t temp_max;   // 1.0 pu 对应的温度 (℃)
    } base;

    // --- 4. 实时测量数据 - 双轨道 ---
    struct {
        float32_t v_in, v_out;
        float32_t i_in_plus, i_in_minus, i_in;
        float32_t i_l1, i_out;
        float32_t temp;
    } pu; // 标幺轨道 (100kHz 环路计算使用)

    struct {
        float32_t v_in, v_out;
        float32_t i_in, i_l1, i_out;
        float32_t p_in, p_out;
        float32_t efficiency;
        float32_t temp;
    } phys; // 物理轨道 (低频显示与保护逻辑使用)

    // --- 5. 控制内核 ---
    struct {
        float32_t target_v_pu;
        float32_t ramp_val_pu;
        float32_t duty;
        float32_t freq_hz;
        uint16_t  deadtime_red;
        uint16_t  deadtime_fed;

        PID_W     v_loop;
        PID_W     i_loop;
        float32_t i_zvs_target;
        bool      pid_enabled;
    } ctrl;

} PowerConverter;

/*==============================================================================
 * 5. 初始化配置包 (Dependency Injection)
 *============================================================================*/
typedef struct {
    const ConverterSpec* spec;           // 物理规格
    const ADC_ModuleConfig* adc_hw;         // 【新增】ADC 模块级硬件配置
    const Sensing_Map* sensing_table;  // 采样映射表
    const PWM_Leg* pwm_legs;       // PWM 桥臂表
    uint16_t                num_sensors;    // 传感器数量
    uint16_t                total_legs;     // 桥臂数量
    ConverterTopology       topology;       // 拓扑模式
} ConverterConfig;

/*==============================================================================
 * 6. 核心接口 API (Public Methods)
 *============================================================================*/

void Sensing_ProcessEngine(PowerConverter* p);
/** @brief 对象初始化：注入配置并完成硬件预设 */
void Converter_Init(PowerConverter* p, const ConverterConfig* config);

/** @brief 采样引擎：自动完成“硬件读取->归一化->写入对象”过程 (50us ISR) */
void Converter_UpdateMeasurements(PowerConverter* p);

/** @brief 控制闭环：根据状态机执行 PID 运算 (50us ISR) */
void Converter_ControlLoop(PowerConverter* p);

/** @brief 状态机调度：管理软启动、保护复位等逻辑 (1ms Task) */
void Converter_StateMachine(PowerConverter* p);

/** @brief 数据转换：将标幺值还原为物理单位用于 UI (100ms Task) */
void Converter_RefreshPhysicalValues(PowerConverter* p);

/** @brief 安全保护检查：检测过压、过流等异常 */
bool Converter_CheckProtection(PowerConverter* p);

/*==============================================================================
 * 7. 外部全局引用
 *============================================================================*/
extern PowerConverter g_Converter;



#ifdef __cplusplus
}
#endif

#endif // BUCK_BOOST_FUCTION_H
