#ifndef BUCK_BOOST_FUCTION_H
#define BUCK_BOOST_FUCTION_H

#pragma DATA_SECTION(g_rules, "controlVariables");


#ifdef __cplusplus
extern "C"
{
#endif

#include "main.h"
//#include "task.h"


//*********ADC参数*****************//
#define ADC_I_GAIN  2.68f/4096.0f
#define ADC_GAIN  2.5f/4095.0f//实测电压增益
//#define ADC_GAIN  0.00034555329 //实测电压增益
//*********ADC参数*****************//
#define ENABLE_VIN  20.0f//输入电压大于20v时才能开启开关管

//*********开环/闭环切换*****************//
//#define OPEN_CONTROL
#define CLOSE_CONTROL
#define Use_feedforward//使用前馈
//*********开环/闭环切换*****************//

#define R 100//假设开机前就知道负载R大小

#define D_MAX   0.88f//闭环功率管最大占空比
#define D_MIN   0.12f//闭环功率管最小占空比


//*********单/双模块选择*********//
//#define simple_mode//靠近罗汉MLCC的半桥
//#define simple_mode2
#define double_mode

//单模块运行时可以关闭以提高输出稳定性
#define K_droop  5.0f
#define K_comp  10.0f

//*********BUCK/BOOST模式切换*********//
#define Uin_default    75.0f
#define Uo_default   400.0f

#define t_dead_default 250
#define I_ZVS_default 1.2f

#define alpha -0.22//负耦合系数
#define Ln 46e-6//自感


#define BianPin
#define Fs_Max 400000
#define Fs_Min 70000

#define USE_DMA
extern float32_t D_set;

typedef struct {
    int uin;            // 输入电压（整数化）
    int uout;           // 输出电压（整数化）
    float32_t p_min;    // 适用最小功率（W）
    float32_t p_max;    // 适用最大功率（W）
    uint16_t tdead;     // 死区设置
    float32_t Izvs;     // 理想负电流
} DeadRule;



//查表初始化
static const DeadRule g_rules[] = {
/*buck*/
    //默认是满载参数 420W-700W适用
    {400, 75, 450.0, 700.0, 280 , 1.5f},   // buck400->75，23W
    {400, 150, 450.0, 700.0, 250 , 1.4f},   // buck400->150,
    {400, 240, 450.0, 700.0, 200 , 0.8f},  //buck400->240,21W

    //80%
    {400, 240,350, 450.0, 180 , 1.0f},  //buck400->240, 19W损耗**

    //60%
    {400, 240,250,350, 150 , 1.0f},  //buck400->240, 19W损耗**

    //20%
    {400, 240,-200,250, 150 , 1.0f},  //buck400->240, 19W损耗**

/*boost*/
    {75, 400,  -30.0, 700.0, 280 , 1.1f},    // boost75->400, 29.2W损耗
    {150, 400,  -30.0, 700.0,260 , 1.2f},   // boost150->400, 22w损耗
    {240, 400,  450.0, 700.0, 220 , 1.2f},   // boost240->400, 15.5w损耗

    //80%
    {240, 400,  350.0, 450.0, 220 , 1.2f},   // boost240->400,

    //60%
    {240, 400,  -100.0, 450.0, 220 , 1.2f},


/*小电压测试*/
    {50,100,-200,100.0, 200,1.0f},
    {50,100, 100.0,200.0, 201,1.1f},
    {50,100,200.0,1000, 240,1.5}, //k_comp = 10

    {75,200,-200,300, 200,1.0f},//k_comp = 10
    {75, 300, -200,700, 280 ,1.1f},    // boost75->400, 29.2W损耗
};



#ifdef __cplusplus
}
#endif

#endif // ADC_H
