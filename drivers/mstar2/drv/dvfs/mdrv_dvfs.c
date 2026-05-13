////////////////////////////////////////////////////////////////////////////////
//
// Copyright (c) 2006-2014 MStar Semiconductor, Inc.
// All rights reserved.
//
// Unless otherwise stipulated in writing, any and all information contained
// herein regardless in any format shall remain the sole proprietary of
// MStar Semiconductor Inc. and be kept in strict confidence
// (¡§MStar Confidential Information¡¨) by the recipient.
// Any unauthorized act including without limitation unauthorized disclosure,
// copying, use, reproduction, sale, distribution, modification, disassembling,
// reverse engineering and compiling of the contents of MStar Confidential
// Information is unlawful and strictly prohibited. MStar hereby reserves the
// rights to any and all damages, losses, costs and expenses resulting therefrom.
//
////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------------------------
//  Include files
//-------------------------------------------------------------------------------------------------

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/platform_device.h>

#ifndef __MDRV_DVFS_H__
#include "mdrv_dvfs.h"
#endif

#define MS_VID_ON   0
#define MS_RIU_BASE 0xfd000000
#define HIGH    1
#define LOW     0

#define SIDD_CPU_THRESHOLD   224
#define OSC_CPU_THRESHOLD    272

#define SIDD_CORE_THRESHOLD   224
#define OSC_CORE_THRESHOLD    272

static struct task_struct *MSdvfs_thread;
U8 isFastIC_CPU = 0;
//U8 isFastIC_CORE = 0;



DEFINE_MUTEX(MDrvDvfsMutex);

//=================================================================================================
U32 MDrvDvfsProc(U32 dwInputCpuClock)
{
    U32 dwOutputCpuClock = 0;

    mutex_lock(&MDrvDvfsMutex);
    dwOutputCpuClock = MHalDvfsProc(dwInputCpuClock / 1000);
    mutex_unlock(&MDrvDvfsMutex);

    return (dwOutputCpuClock * 1000);
}

//GPIO50
static void CPU_VID0_Output(U8 u8level)
{
    /* make sure, keep output mode */
    *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) &= ~BIT1;

    if( u8level )
        *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) |= BIT0; // set H
    else
        *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) &= ~BIT0;
}

//GPIO57
static void CPU_VID1_Output(U8 u8level)
{
    /* make sure, keep output mode */
    *(volatile U16 *)(MS_RIU_BASE + (0x102b02 << 1)) &= ~BIT1;

    if( u8level )
        *(volatile U16 *)(MS_RIU_BASE + (0x102b02 << 1)) |= BIT0; // set H
    else
        *(volatile U16 *)(MS_RIU_BASE + (0x102b02 << 1)) &= ~BIT0;
}

//GPIO51
static void CORE_VID0_Output(U8 u8level)
{
    /* make sure, keep output mode */
    *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) &= ~BIT9;

    if( u8level )
        *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) |= BIT8; // set H
    else
        *(volatile U16 *)(MS_RIU_BASE + (0x2e84 << 1)) &= ~BIT8;
}

static void MstarVIDSet_LG(void)
{
    U16 g_u10VIDOSC = 0;
    U16 g_u10VIDSIDD = 0;

    g_u10VIDOSC = ((*(volatile U16 *)(MS_RIU_BASE + (0x200C << 1))) & 0x0FFF) >> 2;

    g_u10VIDSIDD = ((*(volatile U16 *)(MS_RIU_BASE + (0x200C << 1))) & 0xF000) >> 12;

    g_u10VIDSIDD |= ((*(volatile U16 *)(MS_RIU_BASE + (0x200E << 1))) & 0x003F) << 4;

    printk("[DVFS] OSC = %d, SIDD = %d\n", g_u10VIDOSC, g_u10VIDSIDD);

    if((g_u10VIDSIDD <= SIDD_CPU_THRESHOLD) || (g_u10VIDOSC <= OSC_CPU_THRESHOLD))
    {
        printk("[DVFS] This is Not FastIC \n");
        //set 1.0V
        CPU_VID0_Output(HIGH);
        CPU_VID1_Output(LOW);

    }
    else
    {
        printk("[DVFS] This is FastIC \n");
        //set 0.95V
        CPU_VID0_Output(LOW);
        CPU_VID1_Output(LOW);
    }
}

//=================================================================================================
void MDrvDvfsInit(void)
{
    //MHalDvfsCpuDisplayInit();
    //MHalDvfsCpuTemperature();
    //MHalDvfsRefTemperature();
    //MHalDvfsCpuPowerInit();
    //MHalDvfsCorePowerInit();

    //LG
    //MHalDvfsInit();
    if (MS_VID_ON)
        MstarVIDSet_LG();
    else
        printk("VID is default off !!\n");

    //MSdvfs_thread = kthread_run(MSPoll_DVFS, NULL, "MSDVFS_POLLING");
}
EXPORT_SYMBOL(MDrvDvfsInit);

//=================================================================================================
void MDrvDvfsCpuDisplay(void)
{
    MHalDvfsCpuDisplay();
}

//=================================================================================================
void MDrvDvfsCpuPowerAdjustment(U32 dwCpuPowerVoltage)
{
    MHalDvfsCpuPowerAdjustment(dwCpuPowerVoltage);
}

//=================================================================================================
void MDrvDvfsCorePowerAdjustment(U32 dwCorePowerVoltage)
{
    MHalDvfsCorePowerAdjustment(dwCorePowerVoltage);
}

//=================================================================================================
U32 MDrvDvfsQueryCpuClockByTemperature(void)
{
    U32 dwOutputCpuClock = 0;

    //mutex_lock(&MDrvDvfsMutex);
    dwOutputCpuClock = MHalDvfsQueryCpuClockByTemperature();
    //mutex_unlock(&MDrvDvfsMutex);

    return (dwOutputCpuClock * 1000);
}

//=================================================================================================
static int MDrvDvfsProbe(struct platform_device *pdev)
{
    int wReturnValue = 0;

    if(!(pdev->name) || \
       strcmp(pdev->name, "Mstar_DVFS") || \
       pdev->id != 0)
    {
        wReturnValue = -ENXIO;
    }

    MDrvDvfsInit();

    return wReturnValue;
}

//=================================================================================================
static int MDrvDvfsRemove(struct platform_device *pdev)
{
    return 0;
}

//=================================================================================================
static int MDrvDvfsSuspend(struct platform_device *dev, pm_message_t state)
{
    return 0;
}

//=================================================================================================
static int MDrvDvfsResume(struct platform_device *dev)
{
    MDrvDvfsInit();
    return 0;
}

//=================================================================================================
static struct platform_driver MstarDvfsDriver =
{
    .probe      = MDrvDvfsProbe,
    .remove     = MDrvDvfsRemove,
    .suspend    = MDrvDvfsSuspend,
    .resume     = MDrvDvfsResume,

    .driver =
    {
        .name   = "Mstar_DVFS",
        .owner  = THIS_MODULE,
    }
};

static struct platform_device MstarDvfsDevice =
{
    .name =   "Mstar_DVFS",
    .id = 0,
    .resource = NULL,
    .num_resources = 0,
};

//=================================================================================================
static int __init MDrvDvfsModuleInit(void)
{
    int    err = 0;

    err = platform_device_register(&MstarDvfsDevice);

    if(err < 0)
        printk("DVFS Err: platform_device_register fail, %Xh\n", err);

    err = platform_driver_register(&MstarDvfsDriver);

    if(err < 0)
        printk("DVFS Err: platform_driver_register fail, %Xh\n", err);

    return err;
}

//=================================================================================================
static void __exit MDrvDvfsModuleExit(void)
{
    platform_driver_unregister(&MstarDvfsDriver);

}



//=================================================================================================
module_init(MDrvDvfsModuleInit);
module_exit(MDrvDvfsModuleExit);

MODULE_AUTHOR("MSTAR");
MODULE_DESCRIPTION("Mstar DVFS Driver");
MODULE_LICENSE("GPL");

//=================================================================================================
