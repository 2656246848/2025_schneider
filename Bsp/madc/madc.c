#include "madc.h"
#include "task.h"

//ADC閮ㄥ垎

uint16_t myADCResult[5]={0,0,0,0,0};//Vin銆両in2銆両in1銆乂out銆両out
float32_t real_adc_value[5]={0.0f,0.0f,0.0f,0.0f,0.0f};
//float32_t Vin,Vo,Iin1,Iin2,Io=0.0;

//RAM鍔犻��
#pragma CODE_SECTION(ADC_READ,".TI.ramfunc");
#pragma CODE_SECTION(ADC_save,".TI.ramfunc");
#pragma CODE_SECTION(ADC_cal,".TI.ramfunc");
#pragma CODE_SECTION(V_I_CAL,".TI.ramfunc");
#pragma CODE_SECTION(MyADC_Update,".TI.ramfunc");

//ADC閮ㄥ垎

void MY_Adc_init()
{
    EALLOW;
    ADC_init();
    ADC_ASYSCTL_init();
    myADC_INTERRUPT_init();
    EDIS;
}

void ADC_init(){

    // Analog PinMux for A2/C9
    GPIO_setPinConfig(GPIO_224_GPIO224);//Vin
    // AIO -> Analog mode selected
    GPIO_setAnalogMode(224, GPIO_ANALOG_ENABLED);
    // Analog PinMux for A3/C5/VDAC
    GPIO_setPinConfig(GPIO_242_GPIO242);//Iin2
    // AIO -> Analog mode selected
    GPIO_setAnalogMode(242, GPIO_ANALOG_ENABLED);
    // Analog PinMux for A6
    GPIO_setPinConfig(GPIO_228_GPIO228);//Iin1
    // AIO -> Analog mode selected
    GPIO_setAnalogMode(228, GPIO_ANALOG_ENABLED);
    // Analog PinMux for A11/C0
    GPIO_setPinConfig(GPIO_237_GPIO237);//Vout
    // AIO -> Analog mode selected
    GPIO_setAnalogMode(237, GPIO_ANALOG_ENABLED);
    // Analog PinMux for A15/C7
    GPIO_setPinConfig(GPIO_233_GPIO233);//Iout
    // AIO -> Analog mode selected
    GPIO_setAnalogMode(233, GPIO_ANALOG_ENABLED);

    //myADC0 initialization

    //*****************鏁翠綋璁剧疆
    // ADC Initialization: Write ADC configurations and power up the ADC
    // Configures the ADC module's offset trim
//    ADC_setOffsetTrimAll(ADC_REFERENCE_INTERNAL,ADC_REFERENCE_3_3V);//鍐呴儴

    ADC_setOffsetTrimAll(ADC_REFERENCE_EXTERNAL,ADC_REFERENCE_2_5V);//澶栭儴
    DEVICE_DELAY_US(500) ;

    //鍔犺浇 INL 鏍″噯锛堟瘡涓� ADC 妯″潡鍚勮皟鐢ㄤ竴娆★紱鍑芥暟鍐呴儴浼氬垽鏂� OTP 鏄惁瀛樺湪锛�
      ADC_setINLTrim(ADCA_BASE);
    // Configures the analog-to-digital converter module prescaler.
    ADC_setPrescaler(myADC0_BASE, ADC_CLK_DIV_2_0);
    // Sets the timing of the end-of-conversion pulse
    ADC_setInterruptPulseMode(myADC0_BASE, ADC_PULSE_END_OF_CONV);
    // Powers up the analog-to-digital converter core.
    ADC_enableConverter(myADC0_BASE);
    // Delay for 1ms to allow ADC time to power up
    DEVICE_DELAY_US(5000);

    // SOC Configuration: Setup ADC EPWM channel and trigger settings
    // Disables SOC burst mode.
    ADC_disableBurstMode(myADC0_BASE);
    // Sets the priority mode of the SOCs.
    //ADC_setSOCPriority(myADC0_BASE, ADC_PRI_ALL_ROUND_ROBIN);
    ADC_setSOCPriority(myADC0_BASE, ADC_PRI_ALL_ROUND_ROBIN);//0~4 SOC楂樹紭鍏堢骇

    //*****************鍗曢�氶亾璁剧疆
    // Start of Conversion 0 Configuration
    // Configures a start-of-conversion (SOC) in the ADC and its interrupt SOC trigger.
    //      SOC number      : 0
    //      Trigger         : ADC_TRIGGER_SW_ONLY
    //      Channel         : ADC_CH_ADCIN6
    //      Sample Window   : 100 SYSCLK cycles
    //      Interrupt Trigger: ADC_INT_SOC_TRIGGER_NONE
    //    ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER0, ADC_TRIGGER_SW_ONLY, ADC_CH_ADCIN0, 100U);//杞欢瑙﹀彂
        ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER0, ADC_TRIGGER_EPWM2_SOCA, ADC_CH_ADCIN2, 18U);//Epwm1瑙﹀彂
        ADC_setInterruptSOCTrigger(myADC0_BASE, ADC_SOC_NUMBER0, ADC_INT_SOC_TRIGGER_NONE);
        //ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER1, ADC_TRIGGER_SW_ONLY, ADC_CH_ADCIN1, 100U);
        ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER1, ADC_TRIGGER_EPWM2_SOCA, ADC_CH_ADCIN3, 18U);
        ADC_setInterruptSOCTrigger(myADC0_BASE, ADC_SOC_NUMBER1, ADC_INT_SOC_TRIGGER_NONE);
        //ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER2, ADC_TRIGGER_SW_ONLY, ADC_CH_ADCIN2, 100U);
        ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER2, ADC_TRIGGER_EPWM2_SOCA, ADC_CH_ADCIN6, 18U);
        ADC_setInterruptSOCTrigger(myADC0_BASE, ADC_SOC_NUMBER2, ADC_INT_SOC_TRIGGER_NONE);
        //ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER3, ADC_TRIGGER_SW_ONLY, ADC_CH_ADCIN3, 100U);
        ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER3, ADC_TRIGGER_EPWM2_SOCA, ADC_CH_ADCIN11, 18U);
        ADC_setInterruptSOCTrigger(myADC0_BASE, ADC_SOC_NUMBER3, ADC_INT_SOC_TRIGGER_NONE);
        //ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER4, ADC_TRIGGER_SW_ONLY, ADC_CH_ADCIN3, 100U);
        ADC_setupSOC(myADC0_BASE, ADC_SOC_NUMBER4, ADC_TRIGGER_EPWM2_SOCA, ADC_CH_ADCIN15, 18U);//鏈�灏�15
        ADC_setInterruptSOCTrigger(myADC0_BASE, ADC_SOC_NUMBER4, ADC_INT_SOC_TRIGGER_NONE);


    //*****************涓柇璁剧疆
    // ADC Interrupt 1 Configuration
    //      SOC/EOC number  : 1
    //      Interrupt Source: enabled
    //      Continuous Mode : disabled
    ADC_setInterruptSource(myADC0_BASE, ADC_INT_NUMBER1, ADC_SOC_NUMBER4);//鐢�0鍜�4涓嶇煡閬撴湁娌℃湁鍖哄埆
    ADC_enableInterrupt(myADC0_BASE, ADC_INT_NUMBER1);
    ADC_clearInterruptStatus(myADC0_BASE, ADC_INT_NUMBER1);
    //ADC_disableContinuousMode(myADC0_BASE, ADC_INT_NUMBER1);
    ADC_enableContinuousMode(myADC0_BASE, ADC_INT_NUMBER1);//杩欐牱璁剧疆鍙互鑷姩娓呮涓柇鏍囧織锛屼笉闇�瑕佽繘涓柇灏辫兘杩炵画瑙﹀彂DMA


}

void myADC_INTERRUPT_init(){
    // Interrupt Setings for INT_myADC0_1
//    Interrupt_register(INT_myADC0_1, &INT_myADC0_1_ISR);
//    Interrupt_enable(INT_myADC0_1);
    Interrupt_disable(INT_myADC0_1);//adc涓柇鏍囧織涓嶅湪涓柇閲屾竻闄わ紝鐢盨OCA娓呴櫎
    //AdcaRegs.ADCINTSEL1N2.bit.INT1CONT = 1;      // 鉁� 鑷姩娓呴櫎 INT1 鏍囧織

}

//鍙傝�冪數鍘嬪�煎唴閮�1.65V/2.5V
void ADC_ASYSCTL_init(){
    // asysctl initialization
    // Disables the temperature sensor output to the ADC.
    ASysCtl_disableTemperatureSensor();
    //鍐呴儴鍙傝��
    // Set the analog voltage reference selection to internal.
    ASysCtl_setAnalogReferenceInternal( ASYSCTL_VREFHIA | ASYSCTL_VREFHIC );
    // Set the internal analog voltage reference selection to 1.65V/2.5.
    ASysCtl_setAnalogReference2P5( ASYSCTL_VREFHIA | ASYSCTL_VREFHIC );
    //澶栭儴鍙傝��
    //ASysCtl_setAnalogReferenceExternal( ASYSCTL_VREFHIA | ASYSCTL_VREFHIC );
}


//ADC璇诲彇
void ADC_READ(){
    ADC_forceMultipleSOC(myADC0_BASE, (ADC_FORCE_SOC2 | ADC_FORCE_SOC3 |ADC_FORCE_SOC6 | ADC_FORCE_SOC11 | ADC_FORCE_SOC15));
    if(ADC_getInterruptStatus(myADC0_BASE, ADC_INT_NUMBER1) == false)
   {
    ADC_clearInterruptStatus(myADC0_BASE, ADC_INT_NUMBER1);
   }
}
//ADC瀵勫瓨鍣ㄥ�间繚瀛�
void ADC_save(volatile uint16_t* ADC_Result)
{
    //ADC_Result[0] = AdcaResultRegs.ADCRESULT0;
    ADC_Result[0] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER0);
    ADC_Result[1] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER1);
    ADC_Result[2] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER2);
    ADC_Result[3] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER3);
    ADC_Result[4] = ADC_readResult(ADCARESULT_BASE, ADC_SOC_NUMBER4);
}

//#define Vo_GAIN     1.0101f//杈撳嚭鐢靛帇澧炵泭琛ュ伩
//ADC杞崲
//姝や负鏂版満澧炵泭
void ADC_cal(volatile uint16_t* ADC_Result,float32_t* ADC_Real_value)
{
    ADC_Real_value[0]=ADC_Result[0]*ADC_GAIN;
    ADC_Real_value[1]=ADC_Result[1]*2.6355f/4095.0f;
    ADC_Real_value[2]=ADC_Result[2]*2.611f/4095.0f;
    ADC_Real_value[3]=ADC_Result[3]*ADC_GAIN;
    ADC_Real_value[4]=ADC_Result[4]*2.575f/4095.0f;
}

//鐢靛帇鐢垫祦杞崲
void V_I_CAL(float32_t* FINAL_Result)
{
    MySys.V1 = FINAL_Result[0]*175.2f;
    MySys.V2 = FINAL_Result[3]*109.0f;
    if(MySys.Mode)//buck妯″紡锛岀數娴佹柟鍚戜负姝� 娉ㄦ剰涓ょ妯″紡鐢垫祦鏂瑰悜鐩稿弽锛侊紒锛侊紒
    {
        MySys.I2 = (FINAL_Result[4]-1.33f)/0.1f;
        MySys.I1_1 =(FINAL_Result[2]-1.269f)/0.2f;
        MySys.I1_2 = -(FINAL_Result[1]-1.255f)/0.2f;
    }
    else//boost妯″紡
    {
        MySys.I2 = -(FINAL_Result[4]-1.33f)/0.1f;
        MySys.I1_1 =-(FINAL_Result[2]-1.269f)/0.2f;
        MySys.I1_2 = (FINAL_Result[1]-1.255f)/0.2f;
    }
}

void MyADC_Update(){
    //ADC_READ();//杞欢瑙﹀彂adc鎵嶉渶瑕佽繖涓�姝�
    ADC_save(myADCResult);
#ifndef USE_ADC_FILTER
    ADC_cal(myADCResult,real_adc_value);
#endif
#ifdef USE_ADC_FILTER
    //calculateAverage(myADCResult);
    MedianValueAverageFiltering(myADCResult);
    ADC_cal(ap,real_adc_value);
#endif
    V_I_CAL(real_adc_value);
}

//ADC涓柇
uint32_t cnt=0;
__interrupt void INT_myADC0_1_ISR(void)
{
    cnt++;
    if(cnt>=8000000)
    {
        cnt=0;
    }

    ADC_save(myADCResult);
#ifdef USE_ADC_FILTER
    addToQueue(myADCResult);//娣诲姞鍒伴槦鍒�
#endif
    ADC_clearInterruptStatus(myADC0_BASE, ADC_INT_NUMBER1);
    Interrupt_clearACKGroup(INT_myADC0_1_INTERRUPT_ACK_GROUP);
}
