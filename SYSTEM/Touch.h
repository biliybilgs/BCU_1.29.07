#ifndef __Touch_H_
#define __Touch_H_ 

#ifdef  __cplusplus
extern  "C" {
#endif

#include "stm32f10x.h"
////#include "config.h"	 
#include "DataSave.h"
	
#define TOUCH_DEBUG     //测试

/********************************************************

						  页面编号

********************************************************/
#define SCR_FIRST_PAGE       	0
	
//(俄文)
#define SCR_OVERVIEW_R       	1  //首页
#define SCR_INPUT_PSD_R      	2  //管理员登录
#define SCR_ADMIN_LOGIN_R      	3  //管理员已登录
#define SCR_RUN_BSU_R           4  //运行-总览
#define SCR_RUN_BSU_DETAIL_R    5  //运行-详细
#define SCR_RUN_SYS_R           6  //运行-系统信息
#define SCR_ALM_CURR_R          7  //告警-当前告警
#define SCR_ALM_HIST_R          8  //告警-历史记录
#define SCR_SET_PARA_R          9   //设置-常用参数
#define SCR_SET_CONTACT_R       10  //设置-干接点
#define SCR_SET_MANUAL_R       	11  //设置-手动操作
#define SCR_ABOUT_R             12  //关于
#define SCR_RUN_ENERGY_R        13  //运行-电量

//(英文)
#define SCR_OVERVIEW_E       	21  //
#define SCR_INPUT_PSD_E      	22  //
#define SCR_ADMIN_LOGIN_E      	23  //
#define SCR_RUN_BSU_E           24  //
#define SCR_RUN_BSU_DETAIL_E    25  //
#define SCR_RUN_SYS_E           26  //
#define SCR_ALM_CURR_E          27  //
#define SCR_ALM_HIST_E          28  //
#define SCR_SET_PARA_E          29   //
#define SCR_SET_CONTACT_E       30  //
#define SCR_SET_MANUAL_E       	31  //
#define SCR_ABOUT_E             32  //
#define SCR_RUN_ENERGY_E        33  //运行-电量

//(中文)
#define SCR_OVERVIEW_C       	41  //
#define SCR_INPUT_PSD_C      	42  //
#define SCR_ADMIN_LOGIN_C      	43  //
#define SCR_RUN_BSU_C           44  //
#define SCR_RUN_BSU_DETAIL_C    45  //
#define SCR_RUN_SYS_C           46  //
#define SCR_ALM_CURR_C          47  //
#define SCR_ALM_HIST_C          48  //
#define SCR_SET_PARA_C          49   //
#define SCR_SET_CONTACT_C       50  //
#define SCR_SET_MANUAL_C       	51  //
#define SCR_ABOUT_C             52  //
#define SCR_RUN_ENERGY_C        53  //运行-电量

//(调试)
#define SCR_DEBUG_SAMPLE              101  //调试-采样
#define SCR_DEBUG_STA                 102  //调试-状态
#define SCR_DEBUG_STA_2               103  //调试-状态2
#define SCR_DEBUG_PARA_ADJ            104  //调试-参数-校准
#define SCR_DEBUG_PARA_VOLT           105  //调试-参数-电压
#define SCR_DEBUG_PARA_TEMP           106  //调试-参数-温度
#define SCR_DEBUG_PARA_CURR           107  //调试-参数-电流
#define SCR_DEBUG_PARA_OTHER          108  //调试-参数-其他
#define SCR_DEBUG_CLEAR               109  //调试-统计复位
#define SCR_DEBUG_PARA_OTHER2         110  //调试-参数-其他
#define SCR_DEBUG_PARA_OTHER3         111  //调试-参数-其他
/********************************************************

						寄存器地址

********************************************************/

#define SYS_RTC                   0x10//RTC 时间。 只读
#define SYS_PIC_NOW               0x14//当前显示页面 ID 。 只读

//SCR_OVERVIEW_C

#define BTN_SC_HOME               0x1001
#define BTN_SC_CLR_BEEP           0x1002
#define BTN_SC_ALARM              0x1003

#define BTN_ADMIN_LOGIN           0x1004

#define BTN_RUN                   0x1005
#define BTN_ALARM                 0x1006
#define BTN_SET                   0x1007
#define BTN_ABOUT                 0x1008
#define BTN_DEBUG                 0x1009

#define LAB_BAT_VOLT               0x1101
#define LAB_BAT_CURR               0x1107
#define LAB_BAT_SOC                0x1114
#define LAB_BAT_SOH                0x1118
#define LAB_CELL_AVG_VOLT          0x1122
#define LAB_BAT_MAX_TEMP           0x1125

#define LAB_SYS_STA                0x1129
#define LAB_WORK_STA               0x112F
#define LAB_FAULT_STA              0x1135

#define LAB_BAT_STA                0x113B

//SCR_INPUT_PSD_C
//SCR_INPUT_PSD_E
#define BTN_LOGIN_CANCEL           0x1010
#define BTN_LOGIN_OK               0x1011
#define BTN_ADMIN_INPUT_PSD        0x2000////(0x2000 - 1)
#define LAB_ADMIN_INPUT_PSD        0x2004

#define LAB_HINT                   0x1910

//SCR_ADMIN_LOGOUT_C
//SCR_ADMIN_LOGOUT_E
#define BTN_LOGOUT			0x1012

//SCR_RUN_BSU_C
//SCR_RUN_BSU_E
#define BTN_RUN_BACK               0x100A
#define BTN_RUN_BSU                0x100B
#define BTN_RUN_SYS                0x100C
#define BTN_RUN_ENERGY             0x100D

#define BTN_BSU_NO_SEL             0x1020
#define BTN_BSU_VOLT_01            0x1140
#define BTN_BSU_VOLT_02            0x1143
#define BTN_BSU_VOLT_03            0x1146
#define BTN_BSU_VOLT_04            0x1149
#define BTN_BSU_VOLT_05            0x114C
#define BTN_BSU_VOLT_06            0x114F
#define BTN_BSU_VOLT_07            0x1152
#define BTN_BSU_VOLT_08            0x1155
#define BTN_BSU_VOLT_09            0x1158
#define BTN_BSU_VOLT_10            0x115B
#define BTN_BSU_VOLT_11            0x115E
#define BTN_BSU_VOLT_12            0x1161
#define BTN_BSU_VOLT_13            0x1164
#define BTN_BSU_VOLT_14            0x1167
#define BTN_BSU_VOLT_15            0x116A
#define BTN_BSU_VOLT_16            0x116D
#define BTN_BSU_VOLT_17            0x1170
#define BTN_BSU_VOLT_18            0x1173
#define BTN_BSU_VOLT_19            0x1176
#define BTN_BSU_VOLT_20            0x1179


//SCR_RUN_BSU_DETAIL_C
//SCR_RUN_BSU_DETAIL_E
#define LAB_BSU_NO                0x1200
#define LAB_BSU_CELL_VOLT_01      0x1201
#define LAB_BSU_CELL_VOLT_02      0x1202
#define LAB_BSU_CELL_VOLT_03      0x1203
#define LAB_BSU_CELL_VOLT_04      0x1204
#define LAB_BSU_CELL_VOLT_05      0x1205
#define LAB_BSU_CELL_VOLT_06      0x1206
#define LAB_BSU_CELL_VOLT_07      0x1207
#define LAB_BSU_CELL_VOLT_08      0x1208
#define LAB_BSU_CELL_VOLT_09      0x1209
#define LAB_BSU_CELL_VOLT_10      0x120A
#define LAB_BSU_CELL_VOLT_11      0x120B
#define LAB_BSU_CELL_VOLT_12      0x120C
#define LAB_BSU_CELL_VOLT_13      0x120D
#define LAB_BSU_CELL_VOLT_14      0x120E
#define LAB_BSU_CELL_VOLT_15      0x120F
#define LAB_BSU_CELL_VOLT_16      0x1210

#define LAB_BSU_TEMP_01           0x1211
#define LAB_BSU_TEMP_02           0x1212
#define LAB_BSU_TEMP_03           0x1213
#define LAB_BSU_TEMP_04           0x1214
#define LAB_BSU_TEMP_05           0x1215
#define LAB_BSU_TEMP_06           0x1216

#define LAB_BSU_CELL_STA_01       0x1251
#define LAB_BSU_CELL_STA_02       0x1252
#define LAB_BSU_CELL_STA_03       0x1253
#define LAB_BSU_CELL_STA_04       0x1254
#define LAB_BSU_CELL_STA_05       0x1255
#define LAB_BSU_CELL_STA_06       0x1256
#define LAB_BSU_CELL_STA_07       0x1257
#define LAB_BSU_CELL_STA_08       0x1258
#define LAB_BSU_CELL_STA_09       0x1259
#define LAB_BSU_CELL_STA_10       0x125A
#define LAB_BSU_CELL_STA_11       0x125B
#define LAB_BSU_CELL_STA_12       0x125C
#define LAB_BSU_CELL_STA_13       0x125D
#define LAB_BSU_CELL_STA_14       0x125E
#define LAB_BSU_CELL_STA_15       0x125F
#define LAB_BSU_CELL_STA_16       0x1260

#define LAB_BSU_TEMP_STA_01       0x1261
#define LAB_BSU_TEMP_STA_02       0x1262
#define LAB_BSU_TEMP_STA_03       0x1263
#define LAB_BSU_TEMP_STA_04       0x1264
#define LAB_BSU_TEMP_STA_05       0x1265
#define LAB_BSU_TEMP_STA_06       0x1266

#define LAB_BSU_BALANCE_STA_01       0x1270
#define LAB_BSU_BALANCE_STA_02       0x1271
#define LAB_BSU_BALANCE_STA_03       0x1272
#define LAB_BSU_BALANCE_STA_04       0x1273
#define LAB_BSU_BALANCE_STA_05       0x1274
#define LAB_BSU_BALANCE_STA_06       0x1275
#define LAB_BSU_BALANCE_STA_07       0x1276
#define LAB_BSU_BALANCE_STA_08       0x1277
#define LAB_BSU_BALANCE_STA_09       0x1278
#define LAB_BSU_BALANCE_STA_10       0x1279
#define LAB_BSU_BALANCE_STA_11       0x127A
#define LAB_BSU_BALANCE_STA_12       0x127B
#define LAB_BSU_BALANCE_STA_13       0x127C
#define LAB_BSU_BALANCE_STA_14       0x127D
#define LAB_BSU_BALANCE_STA_15       0x127E
#define LAB_BSU_BALANCE_STA_16       0x127F
#define LAB_BSU_BALANCE_STA_17       0x1280
#define LAB_BSU_BALANCE_STA_18       0x1281
#define LAB_BSU_BALANCE_STA_19       0x1282
#define LAB_BSU_BALANCE_STA_20       0x1283

#define BTN_BSU_PAGE_RETURN           0x1040
#define BTN_BSU_PAGE_UP           	  0x1045
#define BTN_BSU_PAGE_DOWN         	  0x1046

//SCR_RUN_SYS_C
//SCR_RUN_SYS_E
#define LAB_SYS_CELL_MAX_VOLT     		0x1950
#define LAB_SYS_CELL_MIN_VOLT     		0x1953
#define LAB_SYS_MAX_TEMP          		0x1956
#define LAB_SYS_MIN_TEMP          		0x195A
#define LAB_SYS_CELL_MAX_VOLT_BSU     	0x1960
#define LAB_SYS_CELL_MAX_VOLT_NO      	0x1961
#define LAB_SYS_CELL_MIN_VOLT_BSU     	0x1962
#define LAB_SYS_CELL_MIN_VOLT_NO      	0x1963
#define LAB_SYS_MAX_TEMP_BSU          	0x1964
#define LAB_SYS_MAX_TEMP_NO           	0x1965
#define LAB_SYS_MIN_TEMP_BSU          	0x1966
#define LAB_SYS_MIN_TEMP_NO           	0x1967

//SCR_RUN_ENERGY_E
//SCR_RUN_ENERGY_C
//SCR_RUN_ENERGY_R
#define LAB_SYS_COUNT_DAY_CHG     		0x1968
#define LAB_SYS_COUNT_TOL_CHG     		0x1969
#define LAB_SYS_COUNT_DAY_DIS     		0x196A
#define LAB_SYS_COUNT_TOL_DIS     		0x196B
#define LAB_SYS_ENERGY_DAY_CHG     		0x196C
#define LAB_SYS_ENERGY_TOL_CHG     		0x196D
#define LAB_SYS_ENERGY_DAY_DIS     		0x196F
#define LAB_SYS_ENERGY_TOL_DIS     		0x1970
#define LAB_SYS_BACKUP_TIME     		0x1972

//SCR_ALM_CURR_C
//SCR_ALM_CURR_E
#define BTN_ALM_BACK              0x1014     
#define BTN_ALM_CURR              0x1015
#define BTN_ALM_HIST              0x1016


//SCR_ALM_HIST_C
//SCR_ALM_HIST_E
#define BTN_ALM_HIST_PAGE_UP      0x1041     
#define BTN_ALM_HIST_PAGE_DOWN    0x1042     

//SCR_SET_PARA_C
//SCR_SET_PARA_E
#define BTN_SET_BACK              0x1017     
#define BTN_SET_PARA              0x1018
#define BTN_SET_CONTACT           0x1019
#define BTN_SET_MANUAL            0x101A

#define BTN_INPUT_LANG      0x201A
#define BTN_INPUT_ADDR      0x201B
#define BTN_WORK_MODE       0x201C
#define BTN_PARALLEL_NUM    0x201D
#define BTN_INPUT_PWREN     0x201E
#define BTN_INPUT_DATE      0x2010//(0x2010 - 1)
#define BTN_INPUT_TIME      0x2015//(0x2015 - 1)

#define LAB_INPUT_LANG      0x201A
#define LAB_INPUT_ADDR      0x201B
#define LAB_WORK_MODE       0x201C
#define LAB_PARALLEL_NUM    0x201D
#define LAB_GROUP_NUM	    0x201E
#define LAB_INPUT_DATE      0x2010
#define LAB_INPUT_TIME      0x2015

#define BTN_MANUAL_START    0x0043
#define BTN_MANUAL_STOP     0x0044

//SCR_SET_CONTACT_C
//SCR_SET_CONTACT_E

#define BTN_OUT_DEF_01    0x2100
#define BTN_OUT_STA_01    0x2101
#define BTN_OUT_DEF_02    0x2102
#define BTN_OUT_STA_02    0x2103
#define BTN_OUT_DEF_03    0x2104
#define BTN_OUT_STA_03    0x2105
#define BTN_OUT_DEF_04    0x2106
#define BTN_OUT_STA_04    0x2107

#define BTN_IN_DEF_01     0x2108
#define BTN_IN_STA_01     0x2109
#define BTN_IN_DEF_02     0x210A
#define BTN_IN_STA_02     0x210B

//SCR_ABOUT_C
//SCR_ABOUT_E
#define LAB_CTRL_VERSION       0x1900
#define LAB_SCREEN_VERSION     0x1904
#define LAB_BAT_PACK_VERSION   0x1908


//SCR_DEBUG_SAMPLE
#define BTN_DEBUG_BACK        0x1070
#define BTN_DEBUG_CURR        0x1071
#define BTN_DEBUG_STA         0x1072
#define BTN_DEBUG_PARA        0x1073
#define BTN_DEBUG_CLEAR       0x1074

#define LAB_SAMPLE_PAGE_ID	  0x1639

#define LAB_BAT_VOLT_POS1     0x1600   
#define LAB_BAT_VOLT_POS2     0x1608
#define LAB_BAT_VOLT_POS3     0x1610
#define LAB_BAT_VOLT_POS4     0x1618
#define LAB_BAT_VOLT_POS5     0x1620
#define LAB_BAT_VOLT_POS6     0x1628
#define LAB_BAT_VOLT_POS7     0x1630

//SCR_DEBUG_STA
#define LAB_STATUS_PAGE_ID	  0x163A

#define LAB_BAT_BALANCE_CTRL1   0x3000
#define LAB_BAT_BALANCE_CTRL2   0x3010
#define LAB_BAT_BALANCE_CTRL3   0x3020
#define LAB_BAT_BALANCE_CTRL4   0x3030
#define LAB_BAT_BALANCE_CTRL5   0x3040
#define LAB_BAT_BALANCE_CTRL6   0x3050
#define LAB_BAT_BALANCE_CTRL7   0x3060

//SCR_DEBUG_STA_2
#define LAB_DEBUG_STA1   		0x3100
#define LAB_DEBUG_STA2   		0x3110
#define LAB_DEBUG_STA3   		0x3120
#define LAB_DEBUG_STA4   		0x3130
#define LAB_DEBUG_STA5   		0x3140
#define LAB_DEBUG_STA6   		0x3150
#define LAB_DEBUG_STA7   		0x3160

//SCR_DEBUG_PARA_ADJ
#define LAB_DUG_ADJ_REAL_DATA       0x1800

#define BTN_DUG_ADJ_VOLT_POS        0x2020
#define BTN_DUG_ADJ_VOLT_NEG        0x2021
#define BTN_DUG_ADJ_CHGCURR_POS     0x2022
#define BTN_DUG_ADJ_CHGCURR_NEG     0x2023
#define BTN_DUG_ADJ_DISCHGCURR_POS  0x2024
#define BTN_DUG_ADJ_DISCHGCURR_NEG  0x2025
#define BTN_DUG_ADJ_CURR_ZERO_POS  	0x2026
#define BTN_DUG_ADJ_CURR_ZERO_NEG  	0x2027
#define BTN_DUG_ADJ_TEMP1           0x2028
#define BTN_DUG_ADJ_TEMP2           0x2029
#define BTN_DUG_ADJ_VOLT_POS_GND    0x202A
#define BTN_DUG_ADJ_VOLT_NEG_GND    0x202B
#define BTN_DUG_ADJ_INIT_SOC    	0x202C
#define BTN_DUG_ADJ_INIT_SOH	    0x202D
#define BTN_DUG_ADJ_BAT_AH          0x202E
#define BTN_DUG_ADJ_BAT_WH          0x202F

#define LAB_DUG_ADJ_VOLT_POS        0x2020
#define LAB_DUG_ADJ_VOLT_NEG        0x2021
#define LAB_DUG_ADJ_CHGCURR_POS     0x2022
#define LAB_DUG_ADJ_CHGCURR_NEG     0x2023
#define LAB_DUG_ADJ_DISCHGCURR_POS  0x2024
#define LAB_DUG_ADJ_DISCHGCURR_NEG  0x2025
#define LAB_DUG_ADJ_CURR_ZERO_POS  	0x2026
#define LAB_DUG_ADJ_CURR_ZERO_NEG  	0x2027
#define LAB_DUG_ADJ_TEMP1           0x2028
#define LAB_DUG_ADJ_TEMP2           0x2029
#define LAB_DUG_VOLT_POS_GND        0x202A
#define LAB_DUG_VOLT_NEG_GND        0x202B
#define LAB_DUG_ADJ_INIT_SOC    	0x202C
#define LAB_DUG_ADJ_INIT_SOH    	0x202D
#define LAB_DUG_ADJ_BAT_AH          0x202E
#define LAB_DUG_ADJ_BAT_WH          0x202F

#define BTN_DUG_ADJ_PAGE_DOWN       0x107D

//SCR_DEBUG_PARA_VOLT
#define BTN_DUG_CURR_EOD_L1		0x2040
#define BTN_DUG_CURR_EOD_L2		0x2041
#define BTN_DUG_CURR_EOD_L3		0x2042
#define BTN_DUG_CURR_EOD_L4		0x2043
#define BTN_DUG_CELL_UV_EOD_L1	0x2044
#define BTN_DUG_CELL_UV_EOD_L2	0x2045
#define BTN_DUG_CELL_UV_EOD_L3	0x2046
#define BTN_DUG_CELL_UV_EOD_L4	0x2047
#define BTN_DUG_CELL_UP_EOD_L1	0x2048
#define BTN_DUG_CELL_UP_EOD_L2	0x2049
#define BTN_DUG_CELL_UP_EOD_L3	0x204A
#define BTN_DUG_CELL_UP_EOD_L4	0x204B
#define BTN_DUG_BATT_UV_EOD_L1	0x204C
#define BTN_DUG_BATT_UV_EOD_L2	0x204D
#define BTN_DUG_BATT_UV_EOD_L3	0x204E
#define BTN_DUG_BATT_UV_EOD_L4	0x204F
#define BTN_DUG_BATT_UP_EOD_L1	0x2050
#define BTN_DUG_BATT_UP_EOD_L2	0x2051
#define BTN_DUG_BATT_UP_EOD_L3	0x2052
#define BTN_DUG_BATT_UP_EOD_L4	0x2053
#define BTN_DUG_VOLT_CELL_OVER		0x2054
#define BTN_DUG_VOLT_CELL_OVER_P	0x2055
#define BTN_DUG_VOLT_BAT_OVER       0x2056
#define BTN_DUG_VOLT_BAT_OVER_P     0x2057
#define BTN_DUG_VOLT_UNBALANCE1 	0x2058
#define BTN_DUG_VOLT_UNBALANCE2 	0x2059
#define BTN_DUG_VOLT_FLOAT			0x205A
#define BTN_DUG_VOLT_EQUAL			0x205B

#define LAB_DUG_CURR_EOD_L1		0x2040
#define LAB_DUG_CURR_EOD_L2		0x2041
#define LAB_DUG_CURR_EOD_L3		0x2042
#define LAB_DUG_CURR_EOD_L4		0x2043
#define LAB_DUG_CELL_UV_EOD_L1	0x2044
#define LAB_DUG_CELL_UV_EOD_L2	0x2045
#define LAB_DUG_CELL_UV_EOD_L3	0x2046
#define LAB_DUG_CELL_UV_EOD_L4	0x2047
#define LAB_DUG_CELL_UP_EOD_L1	0x2048
#define LAB_DUG_CELL_UP_EOD_L2	0x2049
#define LAB_DUG_CELL_UP_EOD_L3	0x204A
#define LAB_DUG_CELL_UP_EOD_L4	0x204B
#define LAB_DUG_BATT_UV_EOD_L1	0x204C
#define LAB_DUG_BATT_UV_EOD_L2	0x204D
#define LAB_DUG_BATT_UV_EOD_L3	0x204E
#define LAB_DUG_BATT_UV_EOD_L4	0x204F
#define LAB_DUG_BATT_UP_EOD_L1	0x2050
#define LAB_DUG_BATT_UP_EOD_L2	0x2051
#define LAB_DUG_BATT_UP_EOD_L3	0x2052
#define LAB_DUG_BATT_UP_EOD_L4	0x2053

#define LAB_DUG_VOLT_CELL_OVER		0x2054
#define LAB_DUG_VOLT_CELL_OVER_P	0x2055
#define LAB_DUG_VOLT_BAT_OVER       0x2056
#define LAB_DUG_VOLT_BAT_OVER_P     0x2057
#define LAB_DUG_VOLT_UNBALANCE1 	0x2058
#define LAB_DUG_VOLT_UNBALANCE2 	0x2059
#define LAB_DUG_VOLT_FLOAT			0x205A
#define LAB_DUG_VOLT_EQUAL			0x205B

#define BTN_DUG_VOLT_PAGE_UP        0x107E     
#define BTN_DUG_VOLT_PAGE_DOWN      0x107F     

//SCR_DEBUG_PARA_TEMP
#define BTN_DUG_TEMP_START_FUN_C    0x2060
#define BTN_DUG_TEMP_OVER_C         0x2061
#define BTN_DUG_TEMP_OVER_P_C       0x2062
#define BTN_DUG_TEMP_UNDER_C        0x2063
#define BTN_DUG_TEMP_UNDER_P_C      0x2064
#define BTN_DUG_TEMP_START_FUN_DC   0x2065
#define BTN_DUG_TEMP_OVER_DC        0x2066
#define BTN_DUG_TEMP_OVER_P_DC      0x2067
#define BTN_DUG_TEMP_UNDER_DC       0x2068
#define BTN_DUG_TEMP_UNDER_P_DC     0x2069
#define BTN_DUG_POLE_TEMP_F   		0x206A
#define BTN_DUG_POLE_TEMP_P      	0x206B

#define LAB_DUG_TEMP_START_FUN_C    0x2060
#define LAB_DUG_TEMP_OVER_C         0x2061
#define LAB_DUG_TEMP_OVER_P_C       0x2062
#define LAB_DUG_TEMP_UNDER_C        0x2063
#define LAB_DUG_TEMP_UNDER_P_C      0x2064
#define LAB_DUG_TEMP_START_FUN_DC   0x2065
#define LAB_DUG_TEMP_OVER_DC        0x2066
#define LAB_DUG_TEMP_OVER_P_DC      0x2067
#define LAB_DUG_TEMP_UNDER_DC       0x2068
#define LAB_DUG_TEMP_UNDER_P_DC     0x2069
#define LAB_DUG_POLE_TEMP_F   		0x206A
#define LAB_DUG_POLE_TEMP_P      	0x206B

#define BTN_DUG_TEMP_PAGE_UP        0x1080     
#define BTN_DUG_TEMP_PAGE_DOWN      0x1081    


//SCR_DEBUG_PARA_CURR
#define BTN_DUG_VOLT_LIMIT_C		0x2080
#define BTN_DUG_CURR_LIMIT_C		0x2081
#define BTN_DUG_CURR_OVER_C         0x2082
#define BTN_DUG_CURR_OVER_P1_C      0x2083
#define BTN_DUG_CURR_OVER_P2_C      0x2084
#define BTN_DUG_CURR_OVER_P3_C      0x2085

#define BTN_DUG_VOLT_LIMIT_DC		0x2086
#define BTN_DUG_CURR_LIMIT_DC		0x2087
#define BTN_DUG_CURR_OVER_DC        0x2088
#define BTN_DUG_CURR_OVER_P1_DC     0x2089
#define BTN_DUG_CURR_OVER_P2_DC     0x208A
#define BTN_DUG_CURR_OVER_P3_DC		0x208B

#define LAB_DUG_VOLT_LIMIT_C		0x2080
#define LAB_DUG_CURR_LIMIT_C		0x2081
#define LAB_DUG_CURR_OVER_C         0x2082
#define LAB_DUG_CURR_OVER_P1_C      0x2083
#define LAB_DUG_CURR_OVER_P2_C      0x2084
#define LAB_DUG_CURR_OVER_P3_C      0x2085
#define LAB_DUG_VOLT_LIMIT_DC		0x2086
#define LAB_DUG_CURR_LIMIT_DC		0x2087
#define LAB_DUG_CURR_OVER_DC        0x2088
#define LAB_DUG_CURR_OVER_P1_DC     0x2089
#define LAB_DUG_CURR_OVER_P2_DC     0x208A
#define LAB_DUG_CURR_OVER_P3_DC		0x208B

#define BTN_DUG_CURR_PAGE_UP        0x1082     
#define BTN_DUG_CURR_PAGE_DOWN      0x1083     

//SCR_DEBUG_PARA_OTHER
#define BTN_DUG_OTHER_RS485_RATE		0x20A0
#define BTN_DUG_OTHER_CAN_RATE			0x20A1
#define BTN_DUG_OTHER_CELL_NUM			0x20A2
#define BTN_DUG_OTHER_CENTER_LINE	  	0x20A3
#define BTN_DUG_OTHER_HALL			    0x20A4
#define BTN_DUG_OTHER_SOC_TOO_LOW		0x20A5
#define BTN_DUG_OTHER_BSU_NUM			0x20A6

#define LAB_DUG_OTHER_RS485_RATE		0x20A0
#define LAB_DUG_OTHER_CAN_RATE			0x20A1
#define LAB_DUG_OTHER_CELL_NUM			0x20A2
#define LAB_DUG_OTHER_CENTER_LINE		0x20A3
#define LAB_DUG_OTHER_HALL			    0x20A4
#define LAB_DUG_OTHER_SOC_TOO_LOW		0x20A5
#define LAB_DUG_OTHER_BSU_NUM			0x20A6

#define BTN_DUG_OTHER_PAGE_UP       0x1084
#define BTN_DUG_OTHER_PAGE_DOWN     0x1085

//SCR_DEBUG_PARA_OTHER2
#define BTN_DUG_OTHER_FUSE_TEMP_H		0x20A7
#define BTN_DUG_CAN_PROTOCOL			0x20A8
#define BTN_DUG_OTHER_STOP_BITS			0x20A9
#define BTN_DUG_OTHER_PARITY			0x20AA
#define BTN_DUG_CAN_HALL_ENABLE			0x20AB
#define BTN_DUG_BREAKER_EN				0x20AC
#define BTN_DUG_INS_MON_EN				0x20AD

#define LAB_DUG_OTHER_FUSE_TEMP_H		0x20A7
#define LAB_DUG_CAN_PROTOCOL			0x20A8
#define LAB_DUG_OTHER_STOP_BITS			0x20A9
#define LAB_DUG_OTHER_PARITY			0x20AA
#define LAB_DUG_CAN_HALL_ENABLE			0x20AB
#define LAB_DUG_BREAKER_EN				0x20AC
#define LAB_DUG_INS_MON_EN				0x20AD

#define BTN_DUG_OTHER_PAGE2_UP      	0x1086
#define BTN_DUG_OTHER_PAGE2_DOWN    	0x108B

//SCR_DEBUG_PARA_OTHER3
#define BTN_EPO_SIGNAL_STATUS 			0x20AE
#define BTN_PCS_CONSUME_POWER 			0x20AF
#define BTN_PACK_VOLT_DIFF_CHECK 		0x20B0
#define BTN_H2_CONCENTRA_A		 		0x20B1
#define BTN_H2_CONCENTRA_P		 		0x20B2
#define BTN_H2_MONTIOR_ENABLE		 	0x20B3
#define BTN_CURRENT_DEVICE    		 	0x20B4


#define LAB_EPO_SIGNAL_STATUS 			0x20AE
#define LAB_PCS_CONSUME_POWER 			0x20AF
#define LAB_PACK_VOLT_DIFF_CHECK 		0x20B0
#define LAB_H2_CONCENTRA_A 				0x20B1
#define LAB_H2_CONCENTRA_P 				0x20B2
#define LAB_H2_MONTIOR_ENABLE 			0x20B3
#define LAB_CURRENT_DEVICE   			0x20B4


#define BTN_DUG_OTHER_PAGE3_UP      0x108C
///////////////////////////////////////////////////////
#define BTN_DUG_SAMPLE_PAGE_UP		0x1087
#define BTN_DUG_SAMPLE_PAGE_DOWN	0x1088

#define BTN_DUG_STU_PAGE_UP		0x1089
#define BTN_DUG_STU_PAGE_DOWN	0x108A

//SCR_DEBUG_CLEAR
#define BTN_DUG_CLR_DEL_ALM         0x1090     
#define BTN_DUG_CLR_FACT_SET        0x1091     
#define BTN_DUG_CLR_UPGRADE         0x1092 
#define BTN_DUG_CLR_DOWNLOAD        0x1093
#define BTN_DUG_CLR_ENETGY	        0x109A

#define Abs(a) 					    ((a>=0)? a:-a)

#define MAX_NET_IP    0xFF
#define MAX_NET_PORT  0xFFFF

#define COMM_ERR_CNT  10   // 10s

#define COMM_DLY_MS   5

#define BTN_TCH_CHK_ENABLE     0x1FFE
#define BTN_TCH_CHK_DISABLE    0x1FFF

typedef	enum
{
	CMD_SWITCH_PIC = 0x80,
	CMD_READ_LCDREG = 0x81,
	CMD_WRITE_DATA = 0x82,
	CMD_READ_DATA  = 0x83,
}TOUCH_CMD;

typedef	enum
{
	NOT_LOG_IN,        //未登录
	ADMIN_LOGGED_IN,   //已登录
}LOG_STA;

typedef	enum
{
	ENGLISH = 0,
	RUSSIAN = 1,	
	CHINESE = 2,
}LANGUAGE;

typedef	enum
{
	NONE = 0,
	ODD  = 1,	
	EVEN = 2,
}CHECKDIGIT;

typedef	enum
{
	BITS_1 = 0,	
	BITS_2 = 1,
}STOPBIT;

typedef struct{ 
	u8 Year;
    u8 Mon;
    u8 Day;
    u8 Weekday;
    u8 Hour;
    u8 Min;
    u8 Sec;
}RTIME;


typedef struct
{
	u16      SetCurrentPageNum;          //图片序号
	u16      GetCurrentPageNum;          //图片序号
	u8       T2sCnt;
	u8       T5sCnt;
	u8       ClearParaErrHint;
	u32      TouchValueTime;
	u32      DispTime;
	u16      DispDly;
	u8       LogStat;	
	u8       SndBuf[100];                 //发送缓冲区
	u8       SendLen;	
	u8       LcdChangePage;
	u8       longTimeReturnHomePage;
	u16      T15mincnt;
}TOUCH_CTX;
extern TOUCH_CTX    g_TouchCtx;

#define TOUCH_TIMEOUT		100		//100ms

//接收BUF-最大存储5组数据,每组数据长度最大32个字节
#define MAX_RXBUF_NUMS		5
#define MAX_TSFRAME_LEN		32
typedef struct{
		u8 RxBuf[MAX_RXBUF_NUMS][MAX_TSFRAME_LEN];
		u8 Rout;
		u8 Rin;
		u8 Nums;
}TOUCH_RX_QUEUE;
extern TOUCH_RX_QUEUE g_TouchRxQueue;

//发送BUF,缓存区1024个字节,要发送的数据放入buf中,在大循环中执行发送,每次发送一个字节
#define TOUCH_TX_LEN 1024	//历史报警记录，俄文一页8条*80字节=640 Bytes.
typedef struct{
	uint8_t		TxBuf[TOUCH_TX_LEN];
	uint16_t	Txin;
	uint16_t	Txout;
	uint16_t	Txnums;
}TOUCH_TX_QUEUE;
extern TOUCH_TX_QUEUE    g_TouchTxQueue;

extern const unsigned char* AlmStr_Name_C[ALM_ARY_LENGTH];

void fnHisAlm_FirstPage(void);
void fnHisAlm_PrivPage(void);
void fnHisAlm_NextPage(void);
u16 TOUCH_ModbusCRC(u8 *data, u16 len);
//extern const u8 CtrlSoftVer[8];
extern u8 CtrlSoftVer[12];

void TOUCH_init(void);
void TOUCH_Unpack(void);
void TOUCH_process(void);



#ifdef  __cplusplus
}
#endif
#endif
