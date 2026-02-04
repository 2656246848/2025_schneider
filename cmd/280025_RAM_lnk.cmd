/*
 * F280025C_RAM_Debug_FINAL.cmd
 * * 适配芯片: TMS320F280025C
 * 适用模式: RAM 在线调试 (RAM Build/Debug)
 * * --- 核心安全策略 ---
 * 1. M0/M1 严格限制在 0x7FF，保护 0x800 后的外设寄存器。
 * 2. 变量与常量优先放入 LS RAM (本地共享)，确保上电即可读写。
 * 3. 堆栈 (Stack) 放入 LS RAM，防止溢出。
 */

MEMORY
{
   /* F28002x 采用统一内存架构，RAM 调试时统一使用 PAGE 0 以避免分配错误 */
   PAGE 0 :
      /* 启动入口 (保留定义，RAM 调试通常不依赖它) */
      BEGIN         : origin = 0x000000, length = 0x000002

      /* Boot ROM 保留区 (0x002 - 0x127)，不可覆盖 */
      BOOT_RSVD     : origin = 0x000002, length = 0x000126

      /* M0 + M1 RAM
         Start: 0x128 (避开 Boot)
         End:   0x7FF (严格截止！绝对不要延伸到 0x800)
         Size:  0x800 - 0x128 = 0x6D8 */
      RAM_M0M1      : origin = 0x000128, length = 0x0006D8

      /* LS4 - LS7 RAM (本地共享 RAM，8KB)
         Start: 0xA000, End: 0xBFFF
         这是最安全、最大的连续 RAM 块 */
      RAMLS_ALL     : origin = 0x00A000, length = 0x002000

      /* GS0 RAM (全局共享 RAM，2KB)
         Start: 0xC000, End: 0xC7FF
         注意：上电需初始化，建议仅作备份或缓冲区 */
      RAMGS0        : origin = 0x00C000, length = 0x0007FF
	  //RAMGS0        : origin = 0x0000D000, length = 0x000007F8
      /* 复位向量 */
      RESET         : origin = 0x3FFFC0, length = 0x000002
}

SECTIONS
{
   /* --- 1. 程序代码区 --- */
   /* 启动跳转代码：放入 M0 */
   codestart        : > RAM_M0M1,  PAGE = 0

   /* 高速运行代码 (Ramfuncs)：放入 M0M1，实现最快取指 */
   .TI.ramfunc      : > RAM_M0M1,  PAGE = 0

   /* 普通代码段：放入容量最大的 LS RAM */
   .text            : >> RAMLS_ALL, PAGE = 0
   .cinit           : >  RAMLS_ALL, PAGE = 0
   .pinit           : >  RAMLS_ALL, PAGE = 0
   .switch          : >  RAMLS_ALL, PAGE = 0
   .reset           : >  RESET,     PAGE = 0, TYPE = DSECT /* 不使用 */

   /* EABI 格式支持 (消除 #10440-D 警告) */
   .init_array      : >  RAMLS_ALL, PAGE = 0

   /* --- 2. 堆栈区 (Stack) --- */
   /* 关键：必须放在 LS RAM！M0M1 放不下 0x500 的堆栈 */
   .stack           : > RAMLS_ALL,  PAGE = 0

   /* --- 3. 变量与数据区 (Data) --- */
   /* 关键策略：强制放入 LS RAM。
      如果放入 GS0，可能因 GEL 未初始化导致变量读出为 0。
      使用 >> 符号，如果 LS RAM 满了，才溢出到 GS0。 */
   .bss             : >> RAMLS_ALL | RAMGS0, PAGE = 0
   .ebss            : >> RAMLS_ALL | RAMGS0, PAGE = 0
   .data            : >> RAMLS_ALL | RAMGS0, PAGE = 0

   /* --- 4. 常量区 (Const) --- */
   /* 关键：常量表 (Spec, PID系数) 必须确保可读 */
   .const           : >> RAMLS_ALL | RAMGS0, PAGE = 0
   .econst          : >> RAMLS_ALL | RAMGS0, PAGE = 0

   /* --- 5. 动态内存与系统 --- */
   .sysmem          : >> RAMLS_ALL | RAMGS0, PAGE = 0
   .esysmem         : >> RAMLS_ALL | RAMGS0, PAGE = 0

   /* C I/O 缓冲区 (printf用)，可以放在 GS0 */
   .cio             : >  RAMGS0,             PAGE = 0

   /* 处理用户自定义段 (消除 #10247-D 警告) */
   ramgs0           : >  RAMGS0,             PAGE = 0

   /* --- 6. IQmath 库 --- */
   IQmath           : >> RAMLS_ALL, PAGE = 0
   IQmathTables     : >> RAMLS_ALL, PAGE = 0
}

/* * 校验说明:
 * 1. 如果编译报错 #10099 (空间不足)，请检查是否 .text 或 .const 真的超过了 8KB。
 * 2. 此文件已完美避开 0x0800 之后的外设区。
 */
