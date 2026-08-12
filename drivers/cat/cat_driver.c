/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               mcHF QRP 收发器                                    **
 **                             K Atanassov - M0NKA 2014                            **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可协议:		GNU GPLv3                                                      **
 ************************************************************************************/

// 通用头文件
#include "uhsdr_board.h"
#include "cat_driver.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"

#include <stdio.h>
#include "audio_driver.h"
#include "radio_management.h"
#include "config_storage.h"

/**
 * @brief 将输入值限制在 4 位(0-15)范围内
 * @param in 输入值
 * @return 限制后的值(大于 15 时返回 15,否则返回原值)
 */
uint8_t limit_4bits(uint32_t in)
{
    return in > 15 ? 15 : in;
}
// CAT 驱动程序内部数据结构
typedef struct CatDriver
{
    bool    cat_ptt_active;
    CatInterfaceState state;
    CatInterfaceProtocol protocol;
    uint32_t lastbufferadd_time;

} CatDriver;

// CAT 驱动程序状态
CatDriver                  cat_driver;


/**
 * @brief 根据 CAT 命令使能或关闭发射
 * @param enable true 请求发射,false 请求停止发射
 */
static void CatDriver_CatEnableTX(bool enable)
{
    if (enable)
    {
        if(RadioManagement_IsTxDisabled() == false)
        {
            RadioManagement_Request_TxOn();
            cat_driver.cat_ptt_active = true;
        }
    }
    else
    {
        cat_driver.cat_ptt_active = false;
        RadioManagement_Request_TxOff();
    }
}


/**
 * @brief 如果当前发射状态是由 CAT PTT 命令发起的,则返回 true
 * @return 由 CAT PTT 触发的发射返回 true,否则返回 false
 */
bool CatDriver_CatPttActive()
{
    return cat_driver.cat_ptt_active;
}

/**
 * @brief 查询 CW 键是否被按下(通过 USB CDC DTR 控制线检测)
 * @return CW 键按下返回 true,否则返回 false
 */
bool CatDriver_CWKeyPressed()
{
    return cdcvcp_ctrllines.dtr != 0;
}

/**
 * @brief 查询 PTT 键是否被按下(通过 USB CDC RTS 控制线检测)
 * @return PTT 键按下且 RTS PTT 功能使能时返回 true,否则返回 false
 */
bool CatDriver_PTTKeyPressed()
{
    return ts.enable_ptt_rts? (cdcvcp_ctrllines.rts != 0) : false;
}

/**
 * @brief 检测 PTT 键状态是否发生变化
 * @return 与上次相比状态发生变化返回 true,否则返回 false
 */
bool CatDriver_PTTKeyChangedState()
{
    static bool ptt_key_last_state;

    bool curval = CatDriver_PTTKeyPressed();
    bool retval = ptt_key_last_state != curval;
    ptt_key_last_state = curval;

    return retval;
}


/**
 * @brief 获取 CAT 接口的连接状态
 * @return USB 设备已配置返回 CAT_CONNECTED,否则返回 CAT_DISCONNECTED
 */
CatInterfaceState CatDriver_GetInterfaceState()
{
    return hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED?CAT_CONNECTED:CAT_DISCONNECTED;
}


#define CAT_BUFFER_SIZE 256
__IO uint8_t cat_buffer[CAT_BUFFER_SIZE];
__IO int32_t cat_head = 0;
__IO int32_t cat_tail = 0;

/**
 * @brief 查询 CAT 接收缓冲区中可用的数据长度
 * @return 缓冲区中未读取的数据字节数
 */
static uint8_t CatDriver_InterfaceBufferHasData()
{
    int32_t len = cat_head - cat_tail;
    return len < 0?len+CAT_BUFFER_SIZE:len;
}



/**
 * @brief 从 CAT 接收缓冲区头部取出一个字节
 * @param c_ptr 指向用于存放取出字节的指针
 * @return 成功取出返回 1,缓冲区为空返回 0
 */
static int cat_buffer_remove(uint8_t* c_ptr)
{
	int ret = 0;

    if (cat_head != cat_tail)
    {
        int c = cat_buffer[cat_tail];
        cat_tail = (cat_tail + 1) % CAT_BUFFER_SIZE;
        *c_ptr = (uint8_t)c;
        ret++;
    }
    return ret;
}

/* 缓冲区无剩余空间时返回 0 */
/**
 * @brief 向 CAT 接收缓冲区尾部添加一个字节数据
 * @param c 要添加的数据字节
 * @return 成功添加返回 1,缓冲区已满返回 0
 */
int CatDriver_InterfaceBufferAddData(uint8_t c)
{
	int ret = 0;
    int32_t next_head = (cat_head + 1) % CAT_BUFFER_SIZE;

    if (next_head != cat_tail)
    {
        /* 还有空间 */
        cat_buffer[cat_head] = c;
        cat_head = next_head;
        cat_driver.lastbufferadd_time = ts.sysclock;
        ret ++;
    }
    return ret;
}

/**
 * @brief 复位 CAT 接收缓冲区(清空未处理数据)
 */
static void cat_buffer_reset()
{
    cat_tail = cat_head;
}

#define CAT_DRIVER_TIMEOUT 30
// 以 10ms 为单位定义,需要比 mcHF 耗时最长的操作还要长。
// 看起来频段切换耗时最长。
// 根据 FT817 手册,超时时间为 200ms,因此我们使用该值再加一点余量,实际运行良好

/**
 * 同步 CAT 数据与 CAT 解码机制。
 * 由于缓冲区有可能接收到错误数据(至少在启动阶段,
 * 或者外部程序在未完整发送请求数据的情况下停止时),
 * 我们会使请求数据缓冲区中的过期数据失效。
 */
static void cat_driver_sync_data( void)
{
    uint32_t bufsz = CatDriver_InterfaceBufferHasData();
    // 现在我们知道有多少可用数据了
    // 这一步必须在判断数据新旧之前完成,
    // 否则可能发生竞态条件,导致丢弃新数据。

    if (bufsz)
    {
        if ( ts.sysclock - CAT_DRIVER_TIMEOUT > cat_driver.lastbufferadd_time)
        {
            // 如果执行到这里,说明前 bufsz 个字节的数据已超过 200ms
            // 如果在此期间有新字节到达,也没有问题,我们会保留它们,
            // 因为我们只从缓冲区头部移除
            // 前 bufsz 个"过期数据"字节
            while(bufsz)
            {
                uint8_t c;
                cat_buffer_remove(&c);
                bufsz--;
            }
        }
    }
}

/**
 * @brief 从 CAT 接收缓冲区取出指定长度的数据
 * @param Buf 存放取出数据的缓冲区
 * @param Len 要取出的字节数
 * @return 数据足够并成功取出返回 1,数据不足返回 0
 */
static uint8_t CatDriver_InterfaceBufferGetData(uint8_t* Buf,uint32_t Len)
{
    uint8_t res = 0;
    if (CatDriver_InterfaceBufferHasData() >= Len)
    {
        for  (int i = 0; i < Len; i++)
        {
            cat_buffer_remove(&Buf[i]);
        }
        res = 1;
    }
    return res;
}


/**
 * @brief 通过 USB CDC 发送 CAT 应答数据
 * @param Buf 指向待发送数据的指针
 * @param Len 要发送的字节数
 * @return 发送成功返回 1,否则返回 0
 */
static uint8_t CatDriver_InterfaceBufferPutData(uint8_t* Buf,uint32_t Len)
{
    uint8_t res = 0;
    if (CatDriver_GetInterfaceState() == CAT_CONNECTED && Len > 0)
    {
        ;
        res = CDC_Transmit_FS(Buf,Len) == USBD_OK;
    }
    return res;
}


/*

    DUPLEX = ["", "-", "+", "split"]
    # 窄带模式必须放在末尾
    MODES = ["LSB", "USB", "CW", "CWR", "AM", "FM", "DIG", "PKT", "NCW",
             "NCWR", "NFM"]
    TMODES = ["", "Tone", "TSQL", "DTCS"]
    STEPSFM = [5.0, 6.25, 10.0, 12.5, 15.0, 20.0, 25.0, 50.0]
    STEPSAM = [2.5, 5.0, 9.0, 10.0, 12.5, 25.0]
    STEPSSSB = [1.0, 2.5, 5.0]

    # 警告: 频段范围必须按此确切顺序排列
    VALID_BANDS = [
                    (100000, 33000000),  0  // 已使用
                    (33000000, 56000000), 1
                    (76000000, 108000000), 2  // 未使用
                    (108000000, 137000000), 3 // 未使用
                    (137000000, 154000000), 4
                    (420000000, 470000000) 5
                    ]
 */
// 基于 CHIRP 的 ft817.py,gcc 需要对 8 位内的位域分配顺序进行反转
typedef struct {
    uint8_t  mode:3, // LSB、USB……
    unknown1:3,
    tag_default:1, // 是否显示自动生成的名称 CH-XXX
    tag_on_off:1; // 是否显示存储的名称?

    uint8_t freq_range:3,
    is_fm_narrow:1,
    is_cwdig_narrow:1,
    is_duplex:1, // 是否为双工存储信道
    duplex:2; // 偏移量相对于频率条目的解释方式
    // 0 -> 无偏移 / 第二频率
    // 1 -> - 接收频率为 freq - offset
    // 2 -> + 接收频率为 freq + offset
    // 3 -> 异频(split)频率,offset 用于存储第二频率
    uint8_t unknown3:4,
    att:1, // 衰减器开启,未使用
    ipo:1, // IPO 衰减器开启,未使用
    unknown2:1,
    skip:1;

    uint8_t  fm_step:3,
        am_step:3,
        ssb_step:2;

    uint8_t tmode:2,
    unknown4:6;

    uint8_t tx_freq_range:3,  // VFO B?
    tx_mode:3, // VFO B?
    unknown5:2;

    uint8_t tone:6,
    unknown_toneflag:1,
    unknown6:1;

    uint8_t  dcs:7,
    unknown7:1;

    uint16_t rit; // ul16
    uint32_t freq; // ul32 -> 已使用,VFO A
    uint32_t offset; // ul32 -> 已使用,VFO B
    uint8_t  name[8];  // 已使用
} __attribute__((packed)) ft817_memory_t ;

typedef struct {
    uint8_t  fst:1,
        lock:1,
        nb:1,
        pbt:1,
        unknownb:1,
        dsp:1,
        agc:2;
    uint8_t  vox:1,
        vlt:1,
        bk:1,
        kyr:1,
        unknown5:1,
        cw_paddle:1,
        pwr_meter_mode:2;
    uint8_t  vfob_band_select:4,
        vfoa_band_select:4;
    uint8_t  unknowna;
    uint8_t  backlight:2,
        color:2,
        contrast:4;
    uint8_t  beep_freq:1,
        beep_volume:7;
    uint8_t  arts_beep:2,
        main_step:1,
        cw_id:1,
        scope:1,
        pkt_rate:1,
        resume_scan:2;
    uint8_t  op_filter:2,
        lock_mode:2,
        cw_pitch:4;
    uint8_t  sql_rf_gain:1,
        ars_144:1,
        ars_430:1,
        cw_weight:5;
    uint8_t  cw_delay;
    uint8_t  unknown8:1,
        sidetone:7;
    uint8_t  batt_chg:2,
        cw_speed:6;
    uint8_t  disable_amfm_dial:1,
        vox_gain:7;
    uint8_t  cat_rate:2,
        emergency:1,
        vox_delay:5;
    uint8_t  dig_mode:3,
        mem_group:1,
        unknown9:1,
        apo_time:3;
    uint8_t  dcs_inv:2,
        unknown10:1,
        tot_time:5;
    uint8_t  mic_scan:1,
        ssb_mic:7;
    uint8_t  mic_key:1,
        am_mic:7;
    uint8_t  unknown11:1,
        fm_mic:7;
    uint8_t  unknown12:1,
        dig_mic:7;
    uint8_t  extended_menu:1,
        pkt_mic:7;
    uint8_t  unknown14:1,
        pkt9600_mic:7;
    int16_t dig_shift; // il16
    int16_t dig_disp;  // il16
    int8_t  r_lsb_car;
    int8_t  r_usb_car;
    int8_t  t_lsb_car;
    int8_t  t_usb_car;
    uint8_t  unknown15:2,
        menu_item:6;
    uint8_t  unknown16:4,
        menu_sel:4;
    uint16_t unknown17;
    uint8_t  art:1,
        scn_mode:2,
        dw:1,
        pri:1,
        unknown18:1,
        tx_power:2;
    uint8_t  spl:1,
        unknown:1,
        uhf_antenna:1,
        vhf_antenna:1,
        air_antenna:1,
        bc_antenna:1,
        sixm_antenna:1,
        hf_antenna:1;
} __attribute__((packed)) ft871_settings_t ;

typedef struct {
    uint8_t len;
    uint8_t count;
} ft817_block_t;

// FT817(不是 ND 版本!)
const ft817_block_t cloneblock_len[] =
{
        {2,1},      //0  -> 2
        {40,1},     // -> 42
        {208,1},    // -> 250
        {182,1},    // -> 432
        {208,1},    // -> 640
        {182,1},    // -> 822
        {198,1},    // -> 1020
        {53,1},     // -> 1073
        {130,40},   // -> 6273 (+5200)
        {118,1},    // -> 6391
        {118,1}     // -> 6509
};

/*
@0x4:
    ft817_settings_t settings;
@0x2A: -> @42 -> block [2]
        struct mem_struct vfoa[15]; // block[2+3]
        struct mem_struct vfob[15]; // block[4+5]
        struct mem_struct home[4]; //  block[6]...
        struct mem_struct qmb;
        struct mem_struct mtqmb;
        struct mem_struct mtune;   //  ...block[6]

@0x3FD: @1021               // block[7]+1
        uint8_t visible[25];
        uint8_t pmsvisible;

@0x417: @1047
        uint8_t filled[25];      // block[7]+27
        uint8_t pmsfilled;

@0x431: @1073
        struct mem_struct memory[200]; block[9]-block[48]
        struct mem_struct pms[2]; block[49]

@0x18cf: @6351
        uint8_t callsign[7];

        struct mem_struct sixtymeterchannels[5]; // 不属于 FT817,仅 ND 美国版

*/

typedef enum {
    CLONEOUT_INIT = 0,
    CLONEOUT_BLOCK_SEND,
    CLONEOUT_BLOCK_ACK_WAIT,
    CLONEOUT_BLOCK_ACK_NACK,
    CLONEOUT_DONE

} ft817_clone_out_st;
// #define DEBUG_FT817
typedef enum {
    CLONEIN_INIT = 0,
    CLONEIN_BLOCK_RECV,
    CLONEIN_BLOCK_RECV_START,
    CLONEIN_FINAL_PROCESSING,
    CLONEIN_DONE

} ft817_clone_in_st;


typedef enum {
    CAT_INIT = 0,
    CAT_CAT,
    CAT_CLONEOUT,
    CAT_CLONEIN
} ft817_cat_st;


struct FT817
{
    uint8_t req[5];
    ft817_cat_st state;
    ft817_clone_out_st cloneout_state;
    ft817_clone_in_st clonein_state;
// #define DEBUG_FT817
#ifdef DEBUG_FT817
#define FT817_MAX_CMD 100
    uint8_t reqs[FT817_MAX_CMD*5];
    uint32_t cmd_cntr;
#endif
};

#include "ui_driver.h"
#include "uhsdr_board.h"
// FT817 仿真
#if 0
// hamlib 支持的命令列表
static const yaesu_cmd_set_t ncmd[] =
{
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x00 } }, /* 锁定开启 */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x80 } }, /* 锁定关闭 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x08 } }, /* PTT 开启(发射) */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x88 } }, /* PTT 关闭(停止发射) */
    +{ 0, { 0x00, 0x00, 0x00, 0x00, 0x01 } }, /* 设置频率 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 LSB */
    +{ 1, { 0x01, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 USB */
    +{ 1, { 0x02, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 CW */
    +{ 1, { 0x03, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 CWR */
    +{ 1, { 0x04, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 AM */
    +{ 1, { 0x08, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 FM */
    +{ 1, { 0x88, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 FM-N */
    +{ 1, { 0x0a, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 DIG */
    +{ 1, { 0x0c, 0x00, 0x00, 0x00, 0x07 } }, /* 主VFO模式设置为 PKT */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x05 } }, /* CLAR 开启 */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x85 } }, /* CLAR 关闭 */
    { 0, { 0x00, 0x00, 0x00, 0x00, 0xf5 } }, /* 设置 CLAR 频率 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x81 } }, /* 切换 VFO A/B */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x02 } }, /* 异频(split)开启 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x82 } }, /* 异频(split)关闭 */
    { 1, { 0x09, 0x00, 0x00, 0x00, 0x09 } }, /* 设置中继频偏为负(MINUS) */
    { 1, { 0x49, 0x00, 0x00, 0x00, 0x09 } }, /* 设置中继频偏为正(PLUS) */
    { 1, { 0x89, 0x00, 0x00, 0x00, 0x09 } }, /* 设置中继频偏为同频(SIMPLEX) */
    { 0, { 0x00, 0x00, 0x00, 0x00, 0xf9 } }, /* 设置中继偏移频率 */
    { 1, { 0x0a, 0x00, 0x00, 0x00, 0x0a } }, /* 开启 DCS */
    { 1, { 0x2a, 0x00, 0x00, 0x00, 0x0a } }, /* 开启 CTCSS */
    { 1, { 0x4a, 0x00, 0x00, 0x00, 0x0a } }, /* 仅开启 CTCSS 编码器 */
    { 1, { 0x8a, 0x00, 0x00, 0x00, 0x0a } }, /* 关闭 CTCSS/DCS */
    { 0, { 0x00, 0x00, 0x00, 0x00, 0x0b } }, /* 设置 CTCSS 亚音 */
    { 0, { 0x00, 0x00, 0x00, 0x00, 0x0c } }, /* 设置 DCS 编码 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0xe7 } }, /* 获取接收状态 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0xf7 } }, /* 获取发射状态 */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x03 } }, /* 获取频率和模式状态 */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x00 } }, /* 电源唤醒序列 */
    +{ 1, { 0x00, 0x00, 0x00, 0x00, 0x0f } }, /* 开机 */
    { 1, { 0x00, 0x00, 0x00, 0x00, 0x8f } }, /* 关机 */
    ?{ 0, { 0x00, 0x00, 0x00, 0x00, 0xbb } }, /* 读取 EEPROM */
}




#endif

typedef enum {
    FT817EE_INVALID = 0,
    FT817EE_DATA,
    FT817EE_FUNC,
    FT817EE_STOP
} ft817_ee_entry_t;

typedef struct {
    ft817_ee_entry_t type;
    uint16_t start;
    uint16_t end;
    union {
    bool (*funcPtr)(bool read, uint16_t addr, uint8_t* data_p);
    uint8_t value;
    } content;
} ft817_eeprom_emul_t;

// 这里定义了 EEPROM 仿真:
// 对于某些工具,我们可能需要支持读取固定值,
// 甚至支持从 mcHF 读取/写入实际信息。
// 其他所有地址都将返回失败。
/**
 * @brief FT817 EEPROM 仿真的读写处理函数
 * @param readEEPROM true 表示读操作,false 表示写操作
 * @param addr EEPROM 地址
 * @param data_p 写入时指向待写入数据的指针;读取时指向用于存放读取结果的指针
 * @return 地址被支持且处理成功返回 true,否则返回 false
 */
bool CatDriver_Ft817_EEPROM_RW_Func(bool readEEPROM, uint16_t addr, uint8_t* data_p)
{
    bool retval = false;
    if (readEEPROM == false)
    {
        switch(addr)
        {

        case 0x55:
        {
            uint8_t vfo_selection = data_p[0] & 0x81;
            if (
                    (vfo_selection == 0x81 && is_vfo_b() == false)
                    ||
                    (vfo_selection == 0x80 && is_vfo_b() == true)
            )
            {
                // 需要切换当前活动的 VFO
                UiAction_ToggleVfoAB();
                retval = true;
            }
            break;
        }
        }
    }
    else
    {
        switch(addr)
        {
        /*
        HRD:
        case 0x56:

        case 0x57:
        case 0x58:

        case 0x5F:
        case 0x60:

        case 0x80

        case 0x7B:
         */
        case 0x55:
            // 使用者：HRD
            // 位 0：0 -> VFO A，1 -> VFO B
            // 位 5：0 -> 内存，1 -> MTUNE
            // 位 6：未知
            // 位 7：0 -> 内存模式，1 -> VFO
            *data_p = is_vfo_b()? 0x81:0x80;

            // TODO：如果实现内存模式，此处需要更复杂的处理
            retval = true;
            break;
        case 0x65:
            // 低位无关，仅关注位 5-7
            // 000 -> RTTY
            // 001 -> PSK31-L
            // 010 -> PSK31-U
            // 011 -> USER-L
            // 100 -> USER-U
            // 无论当前数字模式如何，我们始终报告 USER-U/USER-L
            // 在 UHSDR 收发器上
            *data_p = RadioManagement_LSBActive(DEMOD_DIGI) ? 0b01100000 : 0b10000000;
            retval = true;
            break;
        case 0x79:
        {
            // 使用者：HRD
            // 位 0-1：发射功率，00 - 高 -> 11：L1（最低）
            // 位 2：未知
            // 位 3：PRI 开启？
            // 位 4：DW 开启？
            // 位 5-6：扫描模式：00 无，10 向上扫描，11 向下扫描
            // 位 7：ART 开启？
            uint8_t powerlevel = 0;
            switch (ts.power_level)
            {
            case PA_LEVEL_MINIMAL:
                powerlevel = 3;
                break;
            case PA_LEVEL_LOW:
                powerlevel = 2;
                break;
            case PA_LEVEL_MEDIUM:
                powerlevel = 1;
                break;
            default:
                // 我们将 5W 和 FULL 都报告为高功率
                // TODO：或者应合并另外两个功率设置？
                powerlevel = 0;
                break;
            }
            *data_p = powerlevel;
            retval = true;
            break;
        }
        case 0x7A:
        {
            // 使用者：HRD、N1MM
            // 位 0-5：天线选择 HF/6m/FM 广播/航空波段/2m/70cm
            // 位 6：未知
            // 位 7 表示异频模式
            *data_p = is_splitmode() ? 0x80:00;
            retval = true;
            break;
        }
        }
    }
    return retval;
}


// WSJT-X：希望读取 0x64，不执行写入
static const ft817_eeprom_emul_t ft817_eeprom[] =
{
        { .type = FT817EE_DATA,     .start = 0,     .end = 3,       .content.value = 0      }, // 校验和
        { .type = FT817EE_DATA,     .start = 4,     .end = 4,       .content.value = 0xD8   }, // 收发器配置
        { .type = FT817EE_DATA,     .start = 5,     .end = 5,     .content.value = 0xBF   }, // 收发器配置
        { .type = FT817EE_DATA,     .start = 0x54,  .end = 0x54,    .content.value = 0xFF }, // 通过请求 0x54 读取 0x55，仅为使 HAMLIB 正常工作
        // （并忽略此值）。如果应用程序确实要读取 0x54 的有效值，这可能会造成问题

        { .type = FT817EE_FUNC,     .start = 0x55,  .end = 0x55,    .content.funcPtr = CatDriver_Ft817_EEPROM_RW_Func }, // VOX 延迟及其他数据，固定值，WSJT-X 所需
        { .type = FT817EE_DATA,     .start = 0x64,  .end = 0x64,    .content.value = 0x00 }, // VOX 延迟及其他数据，固定值，WSJT-X 所需
        { .type = FT817EE_FUNC,     .start = 0x65,  .end = 0x65,    .content.funcPtr = CatDriver_Ft817_EEPROM_RW_Func }, // APO 和数字模式设置，固定值，WSJT-X 所需
        { .type = FT817EE_FUNC,     .start = 0x79,  .end = 0x79,    .content.funcPtr = CatDriver_Ft817_EEPROM_RW_Func }, // VOX 延迟及其他数据，固定值，WSJT-X 所需
        { .type = FT817EE_FUNC,     .start = 0x7A,  .end = 0x7A,    .content.funcPtr = CatDriver_Ft817_EEPROM_RW_Func }, // VOX 延迟及其他数据，固定值，WSJT-X 所需
        { .type = FT817EE_DATA,     .start = 0x7B,  .end = 0x7B,     .content.value = 0x00 }, // 与变更相关，不支持

        { .type = FT817EE_STOP }
};

/** @brief 写入 FT817 EEPROM 仿真数据。 */
static bool CatDriver_Ft817_EEPROM_Write(uint16_t addr,uint8_t* data_p)
{
    bool retval = false;

    for(int idx = 0; ft817_eeprom[idx].type != FT817EE_STOP && addr >= ft817_eeprom[idx].start;idx++)
    {
        if (ft817_eeprom[idx].start <= addr && addr <= ft817_eeprom[idx].end)
        {
            switch(ft817_eeprom[idx].type)
            {
            case FT817EE_FUNC:
                retval = (*ft817_eeprom[idx].content.funcPtr)(false, addr,data_p);
                break;
            default:
                break;
            }
            break;
        }
    }

    return retval;
}

/** @brief 从 FT817 EEPROM 仿真数据读取。 */
static bool CatDriver_Ft817_EEPROM_Read(uint16_t addr,uint8_t* data_p)
{
    bool retval = false;

    for(int idx = 0; ft817_eeprom[idx].type != FT817EE_STOP && addr >= ft817_eeprom[idx].start;idx++)
    {
        if (ft817_eeprom[idx].start <= addr && addr <= ft817_eeprom[idx].end)
        {
            switch(ft817_eeprom[idx].type)
            {
            case FT817EE_DATA:
                *data_p = ft817_eeprom[idx].content.value;
                retval = true;
                break;
            case FT817EE_FUNC:
                retval = (*ft817_eeprom[idx].content.funcPtr)(true, addr,data_p);
                break;
            default:
                break;
            }

            break;
        }
    }

    return retval;
}


typedef enum
{
    FT817_SET_FREQ      = 0x01,
    FT817_GET_FREQ      = 0x03,
    FT817_SPLIT_ON      = 0x02,
    FT817_SPLIT_OFF     = 0x82,
    FT817_PTT_ON        = 0x08,
    FT817_PTT_OFF       = 0x88,
    FT817_MODE_SET      = 0x07,
    FT817_PWR_ON        = 0x0f,
    FT817_TOGGLE_VFO    = 0x81,
    FT817_A7            = 0xa7,
    FT817_EEPROM_READ   = 0xbb,
    FT817_EEPROM_WRITE  = 0xbc,
    FT817_READ_TX_STATE = 0xbd,
    FT817_READ_RX_STATE = 0xe7,
    FT817_PTT_STATE     = 0xf7,
    FT817_NOOP          = 0xff,

    UHSDR_ID            = 0x42, // FT817 未知此命令，因此可用它识别 UHSDR
} Ft817_CatCmd_t;

struct FT817 ft817;


/** @brief 计算克隆数据块校验和。 */
uint8_t CatDriver_Clone_Checksum(uint8_t* buf, size_t len)
{
    uint8_t retval = 0;
    for (int idx = 0; idx < len; idx++)
    {
        retval += buf[idx];
    }
    return retval;
}

/** @brief 准备 FT817 克隆数据块。 */
void CatDriver_BlockPrepare(uint8_t num, uint8_t idx, uint8_t rpt, uint8_t* buf, size_t maxlen)
{
    buf[0] = num;
    if (num == 7)
    {
        buf[2] = 0x1; // Memory[0] visible;
        buf[2+26] = 0x1; // Memory[0] filled;
    }
    if (num == 8)
    {
        ft817_memory_t* mem = (ft817_memory_t*)&buf[1];
        mem->freq=__builtin_bswap32(700100); // 需要转换大端序/小端序！
        mem->tag_on_off = 1;
        mem->freq_range = 0;
        mem->am_step = 1;
        mem->ssb_step = 1;
        mem->tone = 0x08;
        memcpy(&mem->name[0],"A1234567",8);
    }
    buf[cloneblock_len[idx ].len+1] = CatDriver_Clone_Checksum(&buf[1],cloneblock_len[idx].len);
}

/** @brief 接收并校验 FT817 克隆数据块。 */
bool CatDriver_BlockRecv(uint8_t num, uint8_t idx, uint8_t rpt, uint8_t* buf, size_t len)
{
    bool retval = false;

    if (buf[0] == num  && (buf[len - 1]  == CatDriver_Clone_Checksum(&buf[1],len-2)))
    {
        if (num == 8)
        {
            // 此处仅为演示而设置拨盘频率！
            ft817_memory_t* mem = (ft817_memory_t*)&buf[1];
            df.tune_new = __builtin_bswap32(mem[0].freq) * 10;
        }
        retval = true;
    }

    return retval;
}

#define CLONE_CMD_ACK (0x06)

/** @brief 发送 FT817 克隆确认字节。 */
void CatDriver_CloneSendAck()
{
    uint8_t cmd_ack = CLONE_CMD_ACK;
    CatDriver_InterfaceBufferPutData(&cmd_ack,1);
}

/** @brief 发送 FT817 克隆数据块。 */
void CatDriver_BlockSend(uint8_t* buf, size_t len)
{
    CatDriver_InterfaceBufferPutData(buf,len);
}


/** @brief 检查 FT817 克隆确认。 */
bool CatDriver_BlockAck()
{
    bool retval = false;

    while(CatDriver_InterfaceBufferHasData())
    {
        uint8_t c = 0;
        if (CatDriver_InterfaceBufferGetData(&c,1))
        {
            retval =  c == CLONE_CMD_ACK;
            break;
        }
    } 

    return retval;
}


static void CatDriver_HandleCloneOut()
{
    static uint16_t blockIdx = 0;
    static uint16_t blockRpt = 0;
    static uint16_t blockNum = 0;
    static uint8_t buf[256];
    static uint32_t last_sysclk;

    switch (ft817.cloneout_state)
    {
    case CLONEOUT_INIT:
    {
        blockIdx = 0;
        blockRpt = 0;
        blockNum = 0;
        ft817.cloneout_state = CLONEOUT_BLOCK_SEND;
        break;
    }
    case CLONEOUT_BLOCK_SEND:
    {
        CatDriver_BlockPrepare(blockNum,blockIdx,blockRpt,buf,256);
        CatDriver_BlockSend(buf,cloneblock_len[blockIdx].len+2);
        // +2 since we added blocknum and checksum, each 8bit.
        ft817.cloneout_state = CLONEOUT_BLOCK_ACK_WAIT;
        last_sysclk = ts.sysclock + 100;
        break;
    }
    case CLONEOUT_BLOCK_ACK_WAIT:
    {
        if (CatDriver_BlockAck())
        {
            blockNum++;
            blockRpt++;
            if (blockRpt == cloneblock_len[blockIdx].count)
            {
               blockIdx++;
               blockRpt = 0;
            }

            if (blockIdx == 11)
            {
                ft817.cloneout_state = CLONEOUT_DONE;
            }
            else
            {
                ft817.cloneout_state = CLONEOUT_BLOCK_SEND;
            }
        }
        else
        {
            if (last_sysclk < ts.sysclock)
            {
                // 一段时间后我们将放弃
                ft817.cloneout_state = CLONEOUT_BLOCK_ACK_NACK;
            }
        }
        break;
    }
    case CLONEOUT_BLOCK_ACK_NACK:
    {
        ft817.cloneout_state = CLONEOUT_DONE;
        break;
    }
    case CLONEOUT_DONE:
    {
        // 返回普通 CAT 模式并准备下一轮
        ft817.cloneout_state = CLONEOUT_INIT;
        ft817.state = CAT_INIT;
        break;
    }
    }

}

static void CatDriver_HandleCloneIn()
{
    static uint16_t blockIdx = 0;
    static uint16_t blockRpt = 0;
    static uint16_t blockNum = 0;
    static uint8_t buf[256];
    static uint8_t blockWant = 0;
    static uint32_t last_sysclk;

    switch (ft817.clonein_state)
    {
    case CLONEIN_INIT:
    {
        blockIdx = 0;
        blockRpt = 0;
        blockNum = 0;
        ft817.clonein_state = CLONEIN_BLOCK_RECV_START;
        break;
    }
    case CLONEIN_BLOCK_RECV_START:
    {
        last_sysclk = ts.sysclock + 600; // 这足够让 PC 启动 CAT 克隆发送
        blockWant = cloneblock_len[blockIdx].len + 2; // 额外两个字节用于块号和校验和
        ft817.clonein_state = CLONEIN_BLOCK_RECV;
        break;
    }
    case CLONEIN_BLOCK_RECV:
    {
            // 缓冲区能够容纳所有数据包内容，因此可以请求完整长度
        if (CatDriver_InterfaceBufferGetData(buf,blockWant))
        {
            // 分析数据块
            if (CatDriver_BlockRecv(blockNum,blockIdx,blockRpt,buf,blockWant))
            {
                // 继续
                CatDriver_CloneSendAck();
                blockNum++;
                blockRpt++;
                if (blockRpt == cloneblock_len[blockIdx].count)
                {
                    blockIdx++;
                    blockRpt = 0;
                }
                if (blockIdx == 11)
                {
                    // 接收完成，现在进行最终数据处理
                    ft817.clonein_state = CLONEIN_FINAL_PROCESSING;
                }
                else
                {
                    ft817.clonein_state = CLONEIN_BLOCK_RECV_START;
                }

            }
            else
            {
                ft817.clonein_state = CLONEIN_DONE;
            }
        }
        else if (last_sysclk <= ts.sysclock)
        {
            // 超时
            ft817.clonein_state = CLONEIN_DONE;
        }
        break;
    }
    case CLONEIN_FINAL_PROCESSING:
    {
        // TODO：所有信息均已接收，现在处理这些数据
        // 待完成

        // 完成后返回普通 CAT 操作
        ft817.clonein_state = CLONEIN_DONE;
        break;
    }
    case CLONEIN_DONE:
    {
        // 返回普通 CAT 模式并准备下一轮
        ft817.clonein_state = CLONEIN_INIT;
        ft817.state = CAT_INIT;
        break;
    }
    }

}


/** @brief 启动 FT817 克隆发送。 */
bool CatDriver_CloneOutStart()
{
    bool retval = false;
    if (ft817.state == CAT_CAT)
    {
        retval = true;
        ft817.state = CAT_CLONEOUT;
        ft817.cloneout_state = CLONEOUT_INIT;
    }
    return retval;
}

/** @brief 启动 FT817 克隆接收。 */
bool CatDriver_CloneInStart()
{
    bool retval = false;
    if (ft817.state == CAT_CAT)
    {
        retval = true;
        ft817.state = CAT_CLONEIN;
        ft817.clonein_state = CLONEIN_INIT;
    }
    return retval;
}


static void CatDriver_HandleCommands()
{
    uint8_t bc = 0;
    uint8_t resp[32];

    cat_driver_sync_data();

    while (CatDriver_InterfaceBufferGetData(ft817.req,5))
    {
#ifdef DEBUG_FT817
        int debug_idx;
        for (debug_idx = 0; debug_idx < 5 && ft817.cmd_cntr < FT817_MAX_CMD; debug_idx++ )
        {
            ft817.reqs[ft817.cmd_cntr*5+debug_idx] = ft817.req[debug_idx];
        }
        ft817.cmd_cntr++;
#endif

        switch((Ft817_CatCmd_t)ft817.req[4])
        {
        case FT817_SET_FREQ:
        {
            ulong f = 0;
            ulong fdelta;

            if(ts.xlat == 0)
            {
                fdelta = (ts.tx_audio_source == TX_AUDIO_DIGIQ)?AudioDriver_GetTranslateFreq():0;
                // If we are in DIGITAL IQ Output mode, use real tune frequency frequency instead
                // translated RX frequency
            }
            else
            {
                fdelta = 0;
            }

            int fidx;
            for (fidx = 0; fidx < 4; fidx++)
            {
                f *= 100;
                f +=  (ft817.req[fidx] >> 4) * 10 + (ft817.req[fidx] & 0x0f);
            }
            f *= 10;
            df.tune_new = f - fdelta;

            resp[0] = 0;
            bc = 1;
            if(ts.flags1 & FLAGS1_CAT_IN_SANDBOX)           // if running in sandbox store active band
            {
                ts.cat_band_index = ts.band->band_mode;
            }
        }
        break;

        case FT817_GET_FREQ:
        {
            ulong fdelta;

            if(ts.xlat == 0)
            {
                fdelta = (ts.tx_audio_source == TX_AUDIO_DIGIQ)?AudioDriver_GetTranslateFreq():0;
                // If we are in DIGITAL IQ Output mode, send real tune frequency frequency instead
                // translated RX frequency
            }
            else
            {
                fdelta = 0;
            }

            ulong f = (df.tune_new + fdelta  + 5)/ 10;
            ulong fbcd = 0;
            int fidx;
            for (fidx = 0; fidx < 8; fidx++)
            {
                fbcd >>= 4;
                fbcd |= (f % 10) << 28;
                f = f / 10;
            }

            resp[0] = (uint8_t)(fbcd >> 24);
            resp[1] = (uint8_t)(fbcd >> 16);
            resp[2] = (uint8_t)(fbcd >> 8);
            resp[3] = (uint8_t)fbcd;
        }
        switch(ts.dmod_mode)
        {
        case DEMOD_LSB:
            resp[4] = 0;
            break;
        case DEMOD_USB:
            resp[4] = 1;
            break;
        case DEMOD_CW:
            resp[4] = 2 + (ts.cw_lsb==true?1:0);
            break;
            // return 3 if CW in LSB aka CW-R
        case DEMOD_SAM:
        case DEMOD_AM:
            resp[4] = 4;
            break;
        case DEMOD_FM:
            resp[4] = 8;
            break;
        default:
            resp[4] = 1;
        }
        bc = 5;
        break;
        case FT817_MODE_SET:
        {
            resp[0] = 0; // ACK
            bc = 1;

            uint8_t new_mode = ts.dmod_mode;
            bool new_cwlsb = ts.cw_lsb;
            uint32_t new_fmdev5khz = RadioManagement_FmDevIs5khz();
            switch (ft817.req[0])
            {
            case 0: // LSB
                new_mode = DEMOD_LSB;
                break;
            case 1: // USB
                new_mode = DEMOD_USB;
                break;
            case 2: // CW
                new_cwlsb = false;
                new_mode = DEMOD_CW;
                break;
            case 3: // CW-R
                new_cwlsb = true;
                new_mode = DEMOD_CW;
                break;
            case 4: // AM
                new_mode = DEMOD_AM;
                break;
            case 8: // FM
                new_fmdev5khz = true;
                new_mode = DEMOD_FM;
                break;
            case 0x88: // FM-N
                new_fmdev5khz = false;
                new_mode = DEMOD_FM;
                break;
            case 0x0a: // DIG - SSB, side band controlled by some menu configuration in ft817, we use USB here
                new_mode = DEMOD_USB;
                break;
            case 0x0c: // PKT - FM, 9k6
                new_mode = DEMOD_FM;
                break;
            default:
                resp[0] = 0xFF; // NACK
            }
            if  (new_mode != ts.dmod_mode || new_cwlsb != ts.cw_lsb || new_fmdev5khz != RadioManagement_FmDevIs5khz() )
            {
                if(ts.flags1 & FLAGS1_CAT_IN_SANDBOX)           // if running in sandbox store active band
                {
                    ts.cat_band_index = ts.band->band_mode;
                }
                RadioManagement_FmDevSet5khz(new_fmdev5khz);
                ts.cw_lsb = new_cwlsb;
                RadioManagement_SetDemodMode(new_mode);
                UiDriver_UpdateDisplayAfterParamChange();
            }
        }
        break;
        case FT817_PTT_ON:
            resp[0] = cat_driver.cat_ptt_active?0xF0:0x00;
            /* 0xF0 if PTT was already on */

            CatDriver_CatEnableTX(true);

            bc = 1;
            break;
        case FT817_PWR_ON:
            resp[0] = 0;
            bc = 1;
            break;
        case FT817_TOGGLE_VFO:
            UiAction_ToggleVfoAB();
            resp[0] = 0;
            bc = 1;
            break;
        case FT817_SPLIT_ON:
            UiDriver_SetSplitMode(true);
            resp[0] = 0;
            bc = 1;
            break;
        case FT817_SPLIT_OFF:
            UiDriver_SetSplitMode(false);
            resp[0] = 0;
            bc = 1;
            break;
        case FT817_PTT_OFF:
            resp[0] = cat_driver.cat_ptt_active?0x00:0xF0; /* 0xF0 if PTT was already off */
            bc = 1;
            CatDriver_CatEnableTX(false);
            break;
        case FT817_A7: /* A7 */
            resp[0]=0xA7;
            resp[1]=0x02;
            resp[2]=0x00;
            resp[3]=0x04;
            resp[4]=0x67;
            resp[5]=0xD8;
            resp[6]=0xBF;
            resp[7]=0xD8;
            resp[8]=0xBF;
            bc = 9;
            break;
        case FT817_EEPROM_READ:
            // with a full simulation, we would return from 0 to 0x1925 two bytes: data@addr + data@(addr+1)
            // and above 0x1925 only 1 byte. So we call our function and see what it returns.
        {
            resp[0] = 0;
            resp[1] = 0;
            uint16_t ee_addr = (ft817.req[0] << 8) | ft817.req[1];
            if (CatDriver_Ft817_EEPROM_Read(ee_addr,&resp[0]) && ee_addr < 0x1925)
            {
                // please note: in case of second addr being invalid
                // we still return success and two bytes, second data byte is 0 in this case
                CatDriver_Ft817_EEPROM_Read(ee_addr+1,&resp[1]);
                bc = 2;
            }
            // we now check if we are supposed to return config values
            else if (ee_addr > 0x7FFF)
            {
                ConfigStorage_ReadVariable(ee_addr & 0x7FFF, (uint16_t*)&resp[0]);
                bc = 2;
            }
            else
            {
                bc = 1;
            }
            break;
        }
        case FT817_EEPROM_WRITE:
        {
            // no op in most cases
            resp[0] = 0;
            bc = 1;
            uint16_t ee_addr = (ft817.req[0] << 8) | ft817.req[1];
            if (ee_addr < 0x1925)
            {
                CatDriver_Ft817_EEPROM_Write(ee_addr,&ft817.req[2]);
                CatDriver_Ft817_EEPROM_Write(ee_addr+1,&ft817.req[3]);
            }
            else if (ee_addr > 0x7FFF)
            {
                uint16_t ee_value16 = (ft817.req[3] << 8) | ft817.req[2];
                ConfigStorage_WriteVariable(ee_addr & 0x7FFF, ee_value16);
            }

            break;
        }
        case FT817_READ_TX_STATE:
            if(RadioManagement_IsTxDisabled()||(ts.txrx_mode != TRX_MODE_TX))
            {
                resp[0] = 0;
                bc = 1;
            }
            else
            {
                // PWR / SWR
                resp[0] =(limit_4bits(roundf(swrm.fwd_pwr))<<4)+limit_4bits(roundf(swrm.vswr_dampened));
                // ALC / MOD
                resp[1] = (limit_4bits(0)<<4)+limit_4bits(0);
                bc = 2;
            }

            break;
        case FT817_READ_RX_STATE: /* E7 */
            resp[0] = (uint8_t)roundf(sm.s_count*0.5);   //S-Meter signal
            bc = 1;
            break;
        case FT817_PTT_STATE:
        {
            uint8_t tx_state = limit_4bits(roundf(swrm.fwd_pwr));
            tx_state |= is_splitmode() ? 0x20 : 0x00;
            tx_state |= swrm.vswr_dampened > 3.0 ? 0x40 : 0x00;

            // the only correct response when in rx mode is 0xff, confirmed
            // with a real FT-817
            resp[0]= ts.txrx_mode == TRX_MODE_TX ? tx_state : 0xff;
            if(RadioManagement_IsTxDisabled())
            {
                resp[0] = 0xFF;
            }
            bc = 1;
            break;
        }
        case FT817_NOOP: /* FF sent out by HRD */
            break;
            // default:
            // while (1);

        case UHSDR_ID: /* used to identify the UHSDR EXTEND CAT SUPPORT */
            resp[0] = 'U';
            resp[1] = 'H';
            resp[2] = 'S';
            resp[3] = 'D';
            resp[4] = 'R';
            bc = 5;
            break;
            // default:
            // while (1);

        }
        CatDriver_InterfaceBufferPutData(resp,bc);
        /* Return data back */
    }
}

/** @brief 处理 CAT 协议输入与命令。 */
void CatDriver_HandleProtocol()
{

    if (CatDriver_GetInterfaceState() == CAT_DISCONNECTED)
    {
        if (ft817.state != CAT_INIT)
        {
            cat_buffer_reset();
            ft817.state = CAT_INIT;
        }
    }
    else
    {
        switch(ft817.state)
        {
        case CAT_CLONEOUT:
            CatDriver_HandleCloneOut();
            break;
        case CAT_CLONEIN:
            CatDriver_HandleCloneIn();
            break;
        case CAT_INIT:
            ft817.cloneout_state = CLONEOUT_INIT;
            ft817.clonein_state = CLONEIN_INIT;
            ft817.state = CAT_CAT;
            /* fall through */
            /* no break */
        case CAT_CAT:
            CatDriver_HandleCommands();
            break;
        }
    }

#if 1
    // TODO: factor out
    // handle emulated serial PTT Pin Handling
    if (CatDriver_PTTKeyChangedState())
    {
        if (CatDriver_PTTKeyPressed())
        {
            if (CatDriver_CatPttActive() == false)
            {
                CatDriver_CatEnableTX(true);
            }
        }
        else
        {
            if (CatDriver_CatPttActive() == true)
            {
                CatDriver_CatEnableTX(false);
            }
        }
    }
#endif
}
