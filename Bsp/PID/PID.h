#ifndef _PID_H_
#define _PID_H_
#include "main.h"

///*PID参数设定*/
//typedef struct
//{
//    float P;
//    float I;
//    float D;
//} PIDConstants;


/*PID结构体-位置式*/
typedef struct
{
    float32_t sv;//设定值
    float32_t sv_droop;//下垂控制新的设定值
    float32_t pv;//实际值
    float32_t Kp;
    float32_t Kd;
    float32_t Ki;
    float32_t EK;//本次偏差
    float32_t Last_EK;//上次偏差
    float32_t SEK;//历史偏差之和
    float32_t OUT;
    float32_t Last_OUT;
    float32_t OUT_MAX;//限幅
    float32_t OUT_MIN;//限幅
    float32_t feedforward;
    float32_t Derivate_Last; // 上次微分滤波输出
}PID_W;

extern PID_W Vo_pid;

// PID参数
typedef struct {
    float32_t P;
    float32_t I;
    float32_t D;
} PIDConstants;

void PID_W_Init(PID_W *p,PIDConstants *p2,float Set_Vo);//PID参数初始化
//void Get_Vo(PID_W *p);//更新当前值
//void PID_Calc_Pos_W(PID_W *p);//计算PID输出值
//void PID_OUT_DUTY(PID_W *p);
//void Boost_PID_OUT_DUTY(PID_W *p);
//void Droop_Control(PID_W *p);//下垂控制

#endif
