/**
  ******************************************************************************
  * @file    usbh_hid_usage.c 
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件包含用途页面(USAGE page)代码              
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
  *
  * 根据 MCD-ST Liberty 软件许可协议 V2("许可")授权使用;
  * 除非遵守本许可,否则您不得使用本文件。
  * 您可以在以下地址获取本许可副本:
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * 除非适用法律要求或经书面同意,根据本许可分发的软件
  * 按"原样"分发,不附带任何明示或暗示的担保或条件。
  * 有关本许可下的具体权限与限制,
  * 请参见本许可。
  *
  ******************************************************************************
  */
/* 防止递归包含的定义 ----------------------------------------------*/
#ifndef __USDH_HID_USAGE_H
#define __USDH_HID_USAGE_H

#ifdef __cplusplus
 extern "C" {
#endif

/** @addtogroup USBH_LIB
  * @{
  */

/** @addtogroup USBH_CLASS
  * @{
  */

/** @addtogroup USBH_HID_CLASS
  * @{
  */
  
/** @defgroup USBH_HID_USAGE
  * @brief 本文件是 usbh_hid_usage.c 的头文件
  * @{
  */ 


/** @defgroup USBH_HID_USAGE_Exported_Types
  * @{
  */

/****************************************************/
/* HID 1.11 用途页面                             */
/****************************************************/

#define HID_USAGE_PAGE_UNDEFINED  uint16_t (0x00)   /* 未定义 */
/**** 顶层页面 */
#define HID_USAGE_PAGE_GEN_DES    uint16_t (0x01)   /* 通用桌面控制 */
#define HID_USAGE_PAGE_SIM_CTR    uint16_t (0x02)   /* 仿真控制 */
#define HID_USAGE_PAGE_VR_CTR     uint16_t (0x03)   /* 虚拟现实(VR)控制 */
#define HID_USAGE_PAGE_SPORT_CTR  uint16_t (0x04)   /* 运动控制 */
#define HID_USAGE_PAGE_GAME_CTR   uint16_t (0x05)   /* 游戏控制 */
#define HID_USAGE_PAGE_GEN_DEV    uint16_t (0x06)   /* 通用设备控制 */
#define HID_USAGE_PAGE_KEYB       uint16_t (0x07)   /* 键盘/小键盘 */
#define HID_USAGE_PAGE_LED        uint16_t (0x08)   /* LED 指示灯 */
#define HID_USAGE_PAGE_BUTTON     uint16_t (0x09)   /* 按键 */
#define HID_USAGE_PAGE_ORDINAL    uint16_t (0x0A)   /* 序号 */
#define HID_USAGE_PAGE_PHONE      uint16_t (0x0B)   /* 电话设备 */
#define HID_USAGE_PAGE_CONSUMER   uint16_t (0x0C)   /* 消费类设备 */
#define HID_USAGE_PAGE_DIGITIZER  uint16_t (0x0D)   /* 数字化仪 */
/* 0E    保留 */
#define HID_USAGE_PAGE_PID        uint16_t (0x0F)   /* PID 页面(力反馈及相关设备) */
#define HID_USAGE_PAGE_UNICODE    uint16_t (0x10)   /* Unicode 字符设备 */
/* 11-13 保留 */
#define HID_USAGE_PAGE_ALNUM_DISP uint16_t (0x14)   /* 字母数字显示设备 */
/* 15-1f 保留 */
/**** 顶层页面结束 */
/* 25-3f 保留 */
#define HID_USAGE_PAGE_MEDICAL    uint16_t (0x40)   /* 医疗设备 */
/* 41-7F 保留 */
/*80-83 显示器页面 参照《显示器设备 USB 设备类定义》
  84-87 电源页面 参照《电源设备 USB 设备类定义》 */
/* 88-8B 保留 */
#define HID_USAGE_PAGE_BARCODE    uint16_t (0x8C)   /* 条码扫描设备页面 */
#define HID_USAGE_PAGE_SCALE      uint16_t (0x8D)   /* 秤设备页面 */
#define HID_USAGE_PAGE_MSR        uint16_t (0x8E)   /* 磁条读取(MSR)设备 */
#define HID_USAGE_PAGE_POS        uint16_t (0x8F)   /* 销售终端(POS)保留页面 */
#define HID_USAGE_PAGE_CAMERA_CTR uint16_t (0x90)   /* 摄像头控制页面 */
#define HID_USAGE_PAGE_ARCADE     uint16_t (0x91)   /* 街机设备页面 */

/****************************************************/
/* "通用桌面"页面的用途(Usage)定义 */
/****************************************************/
#define HID_USAGE_UNDEFINED     uint16_t (0x00)   /* 未定义 */
#define HID_USAGE_POINTER       uint16_t (0x01)   /* 指针(物理集合) */
#define HID_USAGE_MOUSE         uint16_t (0x02)   /* 鼠标(应用集合) */
/* 03 保留 */
#define HID_USAGE_JOYSTICK      uint16_t (0x04)   /* 摇杆(应用集合) */
#define HID_USAGE_GAMEPAD       uint16_t (0x05)   /* 游戏手柄(应用集合) */
#define HID_USAGE_KBD           uint16_t (0x06)   /* 键盘(应用集合) */
#define HID_USAGE_KEYPAD        uint16_t (0x07)   /* 小键盘(应用集合) */
#define HID_USAGE_MAX_CTR       uint16_t (0x08)   /* 多轴控制器(应用集合) */
/* 09-2F 保留 */
#define HID_USAGE_X             uint16_t (0x30)   /* X 坐标(动态值) */
#define HID_USAGE_Y             uint16_t (0x31)   /* Y 坐标(动态值) */
#define HID_USAGE_Z             uint16_t (0x32)   /* Z 坐标(动态值) */
#define HID_USAGE_RX            uint16_t (0x33)   /* Rx 旋转(动态值) */
#define HID_USAGE_RY            uint16_t (0x34)   /* Ry 旋转(动态值) */
#define HID_USAGE_RZ            uint16_t (0x35)   /* Rz 旋转(动态值) */
#define HID_USAGE_SLIDER        uint16_t (0x36)   /* 滑块(动态值) */
#define HID_USAGE_DIAL          uint16_t (0x37)   /* 拨盘(动态值) */
#define HID_USAGE_WHEEL         uint16_t (0x38)   /* 滚轮(动态值) */
#define HID_USAGE_HATSW         uint16_t (0x39)   /* 帽开关(动态值) */
#define HID_USAGE_COUNTEDBUF    uint16_t (0x3A)   /* 计数缓冲区(逻辑集合) */
#define HID_USAGE_BYTECOUNT     uint16_t (0x3B)   /* 字节计数(动态值) */
#define HID_USAGE_MOTIONWAKE    uint16_t (0x3C)   /* 运动唤醒(单次触发控制) */
#define HID_USAGE_START         uint16_t (0x3D)   /* 启动(开/关控制) */
#define HID_USAGE_SELECT        uint16_t (0x3E)   /* 选择(开/关控制) */
/* 3F 保留 */
#define HID_USAGE_VX            uint16_t (0x40)   /* Vx(动态值) */
#define HID_USAGE_VY            uint16_t (0x41)   /* Vy(动态值) */
#define HID_USAGE_VZ            uint16_t (0x42)   /* Vz(动态值) */
#define HID_USAGE_VBRX          uint16_t (0x43)   /* Vbrx(动态值) */
#define HID_USAGE_VBRY          uint16_t (0x44)   /* Vbry(动态值) */
#define HID_USAGE_VBRZ          uint16_t (0x45)   /* Vbrz(动态值) */
#define HID_USAGE_VNO           uint16_t (0x46)   /* Vno(动态值) */
#define HID_USAGE_FEATNOTIF     uint16_t (0x47)   /* 特性通知(动态值),(动态标志) */
/* 48-7F 保留 */
#define HID_USAGE_SYSCTL        uint16_t (0x80)   /* 系统控制(应用集合) */
#define HID_USAGE_PWDOWN        uint16_t (0x81)   /* 系统关机(单次触发控制) */
#define HID_USAGE_SLEEP         uint16_t (0x82)   /* 系统睡眠(单次触发控制) */
#define HID_USAGE_WAKEUP        uint16_t (0x83)   /* 系统唤醒(单次触发控制) */
#define HID_USAGE_CONTEXTM      uint16_t (0x84)   /* 系统上下文菜单(单次触发控制) */
#define HID_USAGE_MAINM         uint16_t (0x85)   /* 系统主菜单(单次触发控制) */
#define HID_USAGE_APPM          uint16_t (0x86)   /* 系统应用菜单(单次触发控制) */
#define HID_USAGE_MENUHELP      uint16_t (0x87)   /* 系统菜单帮助(单次触发控制) */
#define HID_USAGE_MENUEXIT      uint16_t (0x88)   /* 系统菜单退出(单次触发控制) */
#define HID_USAGE_MENUSELECT    uint16_t (0x89)   /* 系统菜单选择(单次触发控制) */
#define HID_USAGE_SYSM_RIGHT    uint16_t (0x8A)   /* 系统菜单右移(重复触发控制) */
#define HID_USAGE_SYSM_LEFT     uint16_t (0x8B)   /* 系统菜单左移(重复触发控制) */
#define HID_USAGE_SYSM_UP       uint16_t (0x8C)   /* 系统菜单上移(重复触发控制) */
#define HID_USAGE_SYSM_DOWN     uint16_t (0x8D)   /* 系统菜单下移(重复触发控制) */
#define HID_USAGE_COLDRESET     uint16_t (0x8E)   /* 系统冷重启(单次触发控制) */
#define HID_USAGE_WARMRESET     uint16_t (0x8F)   /* 系统热重启(单次触发控制) */
#define HID_USAGE_DUP           uint16_t (0x90)   /* 方向键上(开/关控制) */
#define HID_USAGE_DDOWN         uint16_t (0x91)   /* 方向键下(开/关控制) */
#define HID_USAGE_DRIGHT        uint16_t (0x92)   /* 方向键右(开/关控制) */
#define HID_USAGE_DLEFT         uint16_t (0x93)   /* 方向键左(开/关控制) */
/* 94-9F 保留 */
#define HID_USAGE_SYS_DOCK      uint16_t (0xA0)   /* 系统入坞(单次触发控制) */
#define HID_USAGE_SYS_UNDOCK    uint16_t (0xA1)   /* 系统出坞(单次触发控制) */
#define HID_USAGE_SYS_SETUP     uint16_t (0xA2)   /* 系统设置(单次触发控制) */
#define HID_USAGE_SYS_BREAK     uint16_t (0xA3)   /* 系统中断(单次触发控制) */
#define HID_USAGE_SYS_DBGBRK    uint16_t (0xA4)   /* 系统调试器中断(单次触发控制) */
#define HID_USAGE_APP_BRK       uint16_t (0xA5)   /* 应用中断(单次触发控制) */
#define HID_USAGE_APP_DBGBRK    uint16_t (0xA6)   /* 应用调试器中断(单次触发控制) */
#define HID_USAGE_SYS_SPKMUTE   uint16_t (0xA7)   /* 系统扬声器静音(单次触发控制) */
#define HID_USAGE_SYS_HIBERN    uint16_t (0xA8)   /* 系统休眠(单次触发控制) */
/* A9-AF 保留 */
#define HID_USAGE_SYS_SIDPINV   uint16_t (0xB0)   /* 系统显示反转(单次触发控制) */
#define HID_USAGE_SYS_DISPINT   uint16_t (0xB1)   /* 系统显示仅内部屏幕(单次触发控制) */
#define HID_USAGE_SYS_DISPEXT   uint16_t (0xB2)   /* 系统显示仅外部屏幕(单次触发控制) */
#define HID_USAGE_SYS_DISPBOTH  uint16_t (0xB3)   /* 系统显示内部与外部屏幕(单次触发控制) */
#define HID_USAGE_SYS_DISPDUAL  uint16_t (0xB4)   /* 系统显示双屏(单次触发控制) */
#define HID_USAGE_SYS_DISPTGLIE uint16_t (0xB5)   /* 系统显示内/外屏切换(单次触发控制) */
#define HID_USAGE_SYS_DISP_SWAP uint16_t (0xB6)   /* 系统显示主/副屏交换(单次触发控制) */
#define HID_USAGE_SYS_DIPS_LCDA uint16_t (0xB7)   /* 系统 LCD 显示自动缩放(单次触发控制) */
/* B8-FFFF 保留 */

/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif /* __USDH_HID_USAGE_H */

/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
