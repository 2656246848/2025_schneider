#include "PID.h"
//#include "madc.h"
//#include "mypwm.h"
//#include "myfilter.h"
//#include "link.h"

#define CLAMP(val, lo, hi) do{ if((val)>(hi)) (val)=(hi); else if((val)<(lo)) (val)=(lo); }while(0)





uint16_t err_cnt = 0;

PID_W Vo_pid;
/*-----------------------------------------------设定参数-------------------------------------------------------*/
//buck_PID


/*-------------------------------------------位置式PID参数初始化-------------------------------------------------------*/
void PID_W_Init(PID_W *p, PIDConstants *p2, float32_t Set_Vo)
{
    p->sv = 0.0f;           // 设定输出电压初始值
    p->sv_droop = 0.0f;     // 下垂控制设定输出电压
    p->pv = 0.0f;           // 实际反馈值清零
    p->Kp = p2->P;          // 注入比例系数 P
    p->Ki = p2->I;          // 注入积分系数 I
    p->Kd = p2->D;          // 注入微分系数 D
    p->EK = 0.0f;           // 本次偏差清零
    p->Last_EK = 0.0f;      // 上次偏差清零
    p->SEK = 0.0f;          // 历史偏差之和（积分累加器）清零
    p->Derivate_Last = 0.0f;// 上次微分滤波输出清零
    p->OUT = 0.0f;          // 算法输出清零
    p->Last_OUT = 0.0f;     // 上次算法输出清零
    p->OUT_MIN = 0.1;     // 占空比下限限幅
    p->OUT_MAX = 0.9;     // 占空比上限限幅
    p->feedforward = 0.0f;  // 前馈值初始为 0
}

//
///*-----------------------------------------获取输出电压（sample_time）-------------------------------------------------------*/
//void Get_V2(PID_W *p)//buck模式二次侧输出
//{
//    if(MySys.V2<300.0&&MySys.V2>=0.0)
//        p->pv = MySys.V2;
//}
//
//void Get_V1(PID_W *p)//boost模式一次侧输出
//{
//    if(MySys.V1<800.0&&MySys.V1>=0.0)
//        p->pv = MySys.V1;
//}
///*------------------------------------------------PID计算-------------------------------------------------------*/
//
///*PID*/
////void PID_Calc_Pos_W(PID_W *p)
////{
////    float deadband = 0.5f;
////     float derivate = 0.0f;
////    // ---1. 误差部分保持---
////    p->EK = p->sv - p->pv;
////    CLAMP(p->EK,-250.0f,250.0f);
////
////    // ---2. 死区积分---
////    if(fabsf(p->EK) > deadband)
////        p->SEK += p->EK;
////
////    CLAMP(p->SEK, -(p->OUT_MAX-p->feedforward)/p->Ki,
////                   (p->OUT_MAX-p->feedforward)/p->Ki);
////
////    // ---3. 微分低通---
////    derivate = 0.2f*(p->EK - p->Last_EK) + 0.8f*p->Derivate_Last;
////    p->Derivate_Last = derivate;
////
////    // ========== 核心改动 A：先算完整 PID ==========
////    float raw = p->Kp*p->EK + p->Ki*p->SEK + p->Kd*derivate;
////
////    // ========== 核心改动 B：对 raw 做“平滑限速” ==========
////    float step = raw - p->OUT;                  // 新旧差
////    const float MAX_STEP = 0.03f;               // 你的原阈值
////    CLAMP(step, -MAX_STEP, MAX_STEP);           // 把单步钳进 ±0.03
////    p->OUT += step;                             // 平滑推进
////
////    // ========== 核心改动 C：只有输出真正动了，才保留积分 ==========
////    if(fabsf(step) < 1e-5f)                     // 几乎没动 → 撤销刚才积分
////        p->SEK -= p->EK;
////
////    // ---4. 收尾---
////    p->Last_EK  = p->EK;
////    p->Last_OUT = p->OUT;
////}
//
///*PI*/
//void PID_Calc_Pos_W(PID_W *p)
//{
//    const float deadband  = 0.4f;     // 误差死区
//     const float MAX_STEP  = 0.04f;    // 单次最大占空步进(≈4 %)
//
//     /* --------1. 误差限幅-------- */
//     p->EK = p->sv - p->pv;
//     CLAMP(p->EK, -250.0f, 250.0f);
//
//     /* --------2. 死区内不积分-------- */
//     if(fabsf(p->EK) > deadband)
//         p->SEK += p->EK;
//
//     /* 积分限幅 */
//     float i_lim = (p->OUT_MAX - p->feedforward) / p->Ki;
//     CLAMP(p->SEK, -i_lim, i_lim);
//
//     /* --------3. 只用 PI，去掉 Kd 部分-------- */
//     float raw = p->Kp * p->EK + p->Ki * p->SEK;   // <- 无微分
//
//     /* --------4. 输出限速（slew-rate）-------- */
//     float step = raw - p->OUT;
//     CLAMP(step, -MAX_STEP, MAX_STEP);
//     p->OUT += step;
//
//     /* --------6. 记录历史-------- */
//     p->Last_EK  = p->EK;
//     p->Last_OUT = p->OUT;
//}
//
//void Boost_PID_Calc_Pos_W(PID_W *p)
//{
//    /* ---------- 1. 误差计算 ---------- */
//    if(MySys.Operation_MODE){
//    p->EK = (MySys.ENABLE_Droop) ? (p->sv_droop - p->pv) : (p->sv - p->pv);}
//    else{
//    p->EK = p->sv - p->pv;}
//    CLAMP(p->EK, -420.0f, 420.0f);
//
//    /* ---------- 2. 积分（死区 0.3 V） ---------- */
//    const float deadband = 0.3f;
//    if(fabsf(p->EK) > deadband)
//        p->SEK += p->EK;
//
//    float i_lim = (p->OUT_MAX - p->feedforward) / p->Ki;
//    CLAMP(p->SEK, -i_lim, i_lim);
//
//    /* ---------- 3. PID 原始输出 ---------- */
//    float raw = p->Kp * p->EK + p->Ki * p->SEK + p->Kd * (p->EK - p->Last_EK);
//
//    /* ---------- 4. 输出限速（slew-rate） ---------- */
//    const float MAX_STEP = 0.02f;          // 单次最大占空比步进(≈3 %)
//    float step = raw - p->OUT;
//    CLAMP(step, -MAX_STEP, MAX_STEP);
//    p->OUT += step;
//
////    /* ---------- 5. 防积分风-up：冻结期撤回 ---------- */
////    if(fabsf(step) < 4e-6f)                // 基本没动 → 撤销本轮积分
////        p->SEK -= p->EK;
//
//    /* ---------- 6. 保存历史 ---------- */
//    p->Last_EK  = p->EK;
//    p->Last_OUT = p->OUT;
//}
//
//void Cal_D_real(float D_SET,SysState*p)
//{
//    if(p->Mode)//buck模式
//    {
//        p->D2_real = 1-D_SET-2*p->Fs*p->t_dead*1e-9;//D2对应控制信号是A，A占空比由于死区偏小
//        p->D_real = D_SET;
//    }
//    else
//    {
//        p->D2_real = D_SET-2*p->Fs*p->t_dead*1e-9;
//        p->D_real = 1-D_SET;
//    }
//}
//
//void PID_OUT_DUTY(PID_W *p)
//{
//#ifdef CLOSE_CONTROL
//    if(MySys.ENABLE_PID==1)
//    {
//        Get_V2(p);//计算PID_OUT
//        PID_Calc_Pos_W(p);
//        D_set=p->OUT+p->feedforward;//这里D_set算的是D1占空比
//        if (D_set > D_MAX) D_set = D_MAX;
//        if (D_set < D_MIN) D_set = D_MIN;
//        Cal_D_real(D_set,&MySys);
//    #ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//    #ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//    #ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//    }
//#endif
//#ifndef CLOSE_CONTROL//只用前馈
//    if (Vo_pid.feedforward > D_MAX) Vo_pid.feedforward = D_MAX;
//    if (Vo_pid.feedforward < D_MIN) Vo_pid.feedforward = D_MIN;
//    D_set=p->feedforward;
//    Cal_D_real(D_set,&MySys);
//    #ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//    #ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//    #ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//#endif
//}
//
//void Boost_PID_OUT_DUTY(PID_W *p)
//{
//#ifdef CLOSE_CONTROL
//    if(MySys.ENABLE_PID==1)
//    {
//        Get_V1(p);//计算PID_OUT
//        Boost_PID_Calc_Pos_W(p);
//        D_set=p->OUT+p->feedforward;
//        if (D_set > D_MAX) D_set = D_MAX;
//        if (D_set < D_MIN) D_set = D_MIN;
//        Cal_D_real(D_set,&MySys);
//    #ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//    #ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//    #ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//}
//#endif
//#ifndef CLOSE_CONTROL//开环只用前馈
//    if (Vo_pid.feedforward > D_MAX) Vo_pid.feedforward = D_MAX;
//    if (Vo_pid.feedforward < D_MIN) Vo_pid.feedforward = D_MIN;
//    D_set = Vo_pid.feedforward;
//    Cal_D_real(D_set,&MySys);
//    #ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//    #endif
//    #ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//    #ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//    #endif
//#endif
//}
//
//
//bool droop_locked = false;
//uint16_t unlock_cnt = 0;
//uint16_t fit_cnt = 0;
//
////void Master-slave_current_sharing(PID_W *p)
////{
////
////主从均流控制逻辑
//
////}
//
//void Droop_Control(PID_W *p)
//{
//
//        /*下垂控制*/
////        p->sv_droop  = p->sv - (MySys.I2)*K_droop;// + MySys.V1*K_droop/(2*R);
////        /*主从控制*/
//    //主从均流控制逻辑
//    err_cnt++;
//    if (!rx_err)  // 通信正常
//    {
//        err_cnt = 0;
//
//        float32_t dI = MySys.I2 - MySys.I_rx;
//
//        // 如果已经锁定均流（即认为已均流完成）
//        if (droop_locked)
//        {
//            // 如果误差再次变大，解除锁定的条件（需连续超过 N 次）
//            if (fabsf(dI) > 0.25f)
//            {
//                unlock_cnt++;
//                if (unlock_cnt >= 5)  // 连续5次误差大于阈值，解除锁定
//                {
//                    droop_locked = false;
//                    unlock_cnt = 0;
//                }
//            }
//            else
//            {
//                unlock_cnt = 0;  // 误差回落，清零计数
//            }
//
//            // 锁定状态下，不调节
//            p->sv_droop = p->sv;
//        }
//        else
//        {
//            // 尚未锁定，根据误差调节
//            if (fabsf(dI) > 0.15f)
//            {
//                p->sv_droop = p->sv - dI * K_comp;
//                fit_cnt = 0;
//                if(dI>1.5)
//                {
//                    p->sv_droop = p->sv;//另一台掉线
//                }
//            }
//            else
//            {
//                fit_cnt++;
//                if(fit_cnt>3)
//                // 误差小于锁定阈值，认为已均流完成
//                {
//                    droop_locked = true;//锁住
//                    unlock_cnt = 0;
//                    p->sv_droop = p->sv;
//                    fit_cnt=0;
//                }
//            }
//        }
//    }
//    else  // 通信异常
//    {
//        if (err_cnt >= 10)
//        {
//            p->sv_droop = p->sv;
//            droop_locked = false;  // 通信失败要强制解锁
//            unlock_cnt = 0;
//        }
//    }
//
////        //滤波
////        addToQueue2(p->sv_droop);
////        p->sv_droop = calculateAverage2();
//
//        //限幅
//        if (p->sv_droop > p->sv*1.1f) p->sv_droop = p->sv*1.1f;
//        if (p->sv_droop < p->sv*0.85f) p->sv_droop = p->sv*0.85f;
//
//
//}
