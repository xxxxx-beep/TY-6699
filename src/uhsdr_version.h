/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

#define 	UHSDR_VER_MAJOR			"1"
#define 	UHSDR_VER_MINOR			"0"
#define 	UHSDR_VER_RELEASE		"0"

#define		UHSDR_BOOT_VERS			"5.0.4"


#ifdef SBLA									// 引导加载程序启用附加射频波段 PCB
  #define	UHSDR_BOOT_VER			UHSDR_BOOT_VERS"a"
#elif SBLS									// 引导加载程序启用特殊调试功能
  #define	UHSDR_BOOT_VER			UHSDR_BOOT_VERS"s"
#else										// 标准引导加载程序
  #define	UHSDR_BOOT_VER			UHSDR_BOOT_VERS
#endif

// 需要尾部字符以便在二进制文件中识别版本和构建日期+时间
#define	    UHSDR_VERSION           "fwv-"UHSDR_VER_MAJOR"."UHSDR_VER_MINOR"."UHSDR_VER_RELEASE
#define	    UHSDR_BUILD_DAT         "fwt-"__DATE__ " - " __TIME__
#define	    UHSDR_LICENCE           ""
#define     UHSDR_REPO              ""
