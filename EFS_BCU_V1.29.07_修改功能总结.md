# EFS_BCU_V1.29.07 工程修改功能总结

> **对比基线**：`EFS_BCU_V1.29.06 - 1.26.05上增万转关机信号不保持__单体低于2.8V后校准SOC的迪文屏显示__添加上位机均衡应答帧(lsy20261114)`  
> **当前版本**：`EFS_BCU_V1.29.07 - 1.26.06上增`  
> **整理日期**：2026-12-02  
> **变更统计**：共涉及 **7 个文件**（`SYSTEM/Pack.h`、`SYSTEM/Pack.c`、`SYSTEM/BmsCtrl.c`、`SYSTEM/Modbus.c`、`SYSTEM/Touch.c`、`HARDWARE/GPIO/gpio.c`、`USER/BMS-MOD.uvprojx`），无新增/删除源码文件。

---

## 一、变更总览表

| 序号 | 变更类别 | 功能模块 | 涉及文件 | 变更性质 |
| :---: | :--- | :--- | :--- | :---: |
| 1 | 主动均衡策略 | 充电等待态使能均衡 + 继电器吸合硬校验 | `BmsCtrl.c`、`Pack.c` | 正式功能 |
| 2 | 主动均衡策略 | 五态统一压差门槛 + 放电态均放增加 3.4V 门限 | `Pack.c` | 正式功能 |
| 3 | 主动均衡时序 | 缩短轮间等待间隔、延长单轮均充/均放保持时长 | `Pack.h` | 正式功能 |
| 4 | 均衡数据监控 | 新增单电芯累计均充/均放时长统计及 Modbus 上报 | `Pack.h`、`Pack.c`、`Modbus.c` | 正式功能 |
| 5 | 版本与基础配置 | 软件版本号升级、工作灯闪烁频率、Flash 分区大小修正 | `Touch.c`、`gpio.c`、`BMS-MOD.uvprojx` | 配置/标识 |
| 6 | 充放电限流 | 充电高低压阶梯限流临时统一放开至 0.5C | `BmsCtrl.c` | **测试临时改动** |

---

## 二、正式功能修改详情

### 1. 均衡使能条件拓展：新增“充电等待”均衡 + 接触器吸合安全校验

- **修改目的**：
  1. 允许电池在放空进入“充电等待（`WAIT_CHG_MODE`）”后继续开展主动均衡，利用等待期拉平电芯压差；
  2. 增加硬件安全联锁：必须至少有一个充/放电接触器处于吸合状态才允许开启均衡，所有接触器断开时立刻停止均衡，防止无主回路支撑时误动作。
- **代码位置与改动**：
  1. [BmsCtrl.c (L2164-L2166)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/BmsCtrl.c#L2164-L2166)（`fnTurnToWaitChgMode()`）：
     - 原逻辑：`g_Ctrl.BalPowEn = 0;`（充电等待禁能均衡电源）
     - 新逻辑：`g_Ctrl.BalPowEn = 1;`（充电等待使能均衡电源）
  2. [Pack.c (L38-L39)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L38-L39)：
     - 新增接触器掩码宏：
       ```c
       #define BAL_RLY_MASK  (CHG_CONTACT1_STA | CHG_CONTACT2_STA | DIS_CHG_CONTACT1_STA | DIS_CHG_CONTACT2_STA)
       ```
  3. [Pack.c (L1165-L1173)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L1165-L1173)（`PACK_BalCtrl()`）：
     - 状态机强制复位条件由 `g_Ctrl.BalPowEn == 0` 改为 `(g_Ctrl.BalPowEn == 0) || ((g_Data.Sys.RelaySta & BAL_RLY_MASK) == 0)`；
     - `PACK_BAL_IDEL` 启动条件由 `g_Ctrl.BalPowEn == 1` 改为 `(g_Ctrl.BalPowEn == 1) && ((g_Data.Sys.RelaySta & BAL_RLY_MASK) != 0)`。

---

### 2. 均衡触发门槛优化：五态统一压差门槛 + 放电态均放增设 3.4V 门限

- **修改目的**：
  1. 统一各工作模式下的压差触发门槛，并将 `WAIT_CHG_MODE` 纳入允许均衡状态；
  2. 解决放电过程中中低电压平台期无意义均放的问题——放电状态下电芯最高电压通常低于 3.3V，增加 `>= 3.4V` 门限后，放电过程只专注于给落单低电芯补电（均充），避免对未满电芯误放水；而在充电/静置/等待状态下仍仅按压差判断，不影响正常均放。
- **代码位置与改动**：
  1. [Pack.c (L795-L806)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L795-L806)（`PACK_BalJudge()`）：
     - 原逻辑：`ALONE_MODE` 门槛为 `15mV`；`CHARGE_MODE / DISCHG_MODE / WAIT_DIS_MODE` 为 `25mV`；`WAIT_CHG_MODE` 为 `0`（不均衡）。
     - 新逻辑：`ALONE_MODE`、`CHARGE_MODE`、`DISCHG_MODE`、`WAIT_CHG_MODE`、`WAIT_DIS_MODE` 全部统一开启均衡，当前代码中门槛值设为 **`u16BalDiff = 20`**（20mV）。
  2. [Pack.c (L1034-L1055)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L1034-L1055)（`PACK_BalJudge()` 单边系统均放 1 与均放 2 判断）：
     - 原逻辑：仅判断 `CellMax >= CellAvgVolt + u16BalDiff`（以及次高 `CellMaxPos2`）。
     - 新逻辑：
       ```c
       // discharge 1
       if( (g_Data.Sys.CellMax >= (g_Data.Sys.CellAvgVolt + u16BalDiff))
        && ((DISCHG_MODE != g_Data.Sys.gbBattSta) || (g_Data.Sys.CellMax >= 3400)) )

       // discharge 2
       if( (g_Data.Sys.CellMaxPos2 >= (g_Data.Sys.CellAvgVolt + u16BalDiff))
        && ((DISCHG_MODE != g_Data.Sys.gbBattSta) || (g_Data.Sys.CellMaxPos2 >= 3400)) )
       ```
     - 效果对照：

       | 系统状态 | 均放判断条件 | 实际行为 |
       | :--- | :--- | :--- |
       | 充电 / 静置 / 待充 / 待放 | `最高(次高) >= 平均 + u16BalDiff` | 不限绝对电压，压差达标即允许均放 |
       | 放电（`DISCHG_MODE`） | `最高(次高) >= 平均 + u16BalDiff` **且** `>= 3400mV` | 常规放电电压低于 3.4V 时不均放，专注低电芯均充 |

---

### 3. 均衡时序参数调整（提升均衡效率与占空比）

- **修改目的**：大幅缩短每轮均衡结束后的空闲等待时间，同时延长单轮均充/均放持续通电时长，且不再区分常规段与末端长间隔，显著提升主动均衡的实际能量搬运效率。
- **代码位置**：[Pack.h (L43-L47)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.h#L43-L47)

| 宏定义 | 说明 | V1.29.06 原值 | V1.29.07 现值 | 备注 |
| :--- | :--- | :---: | :---: | :--- |
| `PACK_BAL_INTERVAL` | 常规均衡间隔 | `10000 ms` | **`3800 ms`** | 与 `1200ms` 电压回落时间合计 `5s` |
| `PACK_BAL_INTERVAL_2` | 末端均衡间隔 | `50000 ms` | **`3800 ms`** | 取消高低端段区分，统一合计 `5s` |
| `PACK_BAL_CHG_TOUT` | 单轮均充保持时间 | `4000 ms` | **`15000 ms`** | 延长至 `15s`（注：阶段性测试曾设为 25s，当前为 15s） |
| `PACK_BAL_DISCHG_TOUT` | 单轮均放保持时间 | `2500 ms` | **`15000 ms`** | 延长至 `15s` |

---

### 4. 新增单电芯累计均衡时长统计及 Modbus 调试帧上送

- **修改目的**：便于测试与运维人员在 RS485 上位机实时观测每颗目标电芯的实际累计均充、均放时长，定量评估主动均衡工作量与通道覆盖情况。
- **代码位置与改动**：
  1. **统计模块** — [Pack.h (L231-L233)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.h#L231-L233)、[Pack.c (L41-L91)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L41-L91)、[Pack.c (L1163)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L1163)：
     - 新增全局统计表 `u32 g_BalTimeChg[16][16]`（均充累计秒数）与 `u32 g_BalTimeDis[16][16]`（均放累计秒数）。
     - 新增 `PACK_BalTimeStat()` 并在 `PACK_BalCtrl()` 入口处调用：每 `1s` 采样一次（异常长延时保护上限 `300s`），自动跳过通信异常包，直接依据各 BMU 回报的实际均衡状态位图 `BalStaChg` / `BalStaDischg` 逐电芯累加，结果不受 BCU 状态机误差影响。
  2. **Modbus 上送扩展** — [Modbus.c (L14)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Modbus.c#L14)、[Modbus.c (L932-L999)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Modbus.c#L932-L999)：
     - 引入 `Check.h`，新增静态查询函数 `s_u32BalTimeGet()`（带包号 `1~16`、芯号 `1~16` 越界防护）。
     - 在 `Modbus_DebugData()` 中追加 8 个寄存器（`TempBuf[217..224]`），按**低 16 位在前、高 16 位在后**（32 位无符号整型，单位：秒）上送当前 4 路目标电芯累计时长：

       | 寄存器索引（`HostComm.TempBuf`） | 数据含义 | 格式 |
       | :---: | :--- | :--- |
       | `217`（低16位）、`218`（高16位） | 均充通道 1 目标电芯累计均充时长 | `u32`，单位：秒 |
       | `219`（低16位）、`220`（高16位） | 均充通道 2 目标电芯累计均充时长 | `u32`，单位：秒 |
       | `221`（低16位）、`222`（高16位） | 均放通道 1 目标电芯累计均放时长 | `u32`，单位：秒 |
       | `223`（低16位）、`224`（高16位） | 均放通道 2 目标电芯累计均放时长 | `u32`，单位：秒 |

---

### 5. 版本号、指示灯与工程 Flash 分区配置

1. **软件版本号升级** — [Touch.c (L43)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Touch.c#L43)：
   - `CtrlSoftVer` 由 `"V1.29.06    "` 更新为 **`"V1.29.07    "`**。
2. **工作 LED 闪烁周期调整** — [gpio.c (L862)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/HARDWARE/GPIO/gpio.c#L862)（`GPIO_LedWork()`）：
   - 指示灯翻转间隔由 `1000ms` 修改为 **`500ms`**（便于现场通过肉眼直观区分新固件已正常运行）。
3. **Keil 工程片内 Flash 分区配置修正** — [BMS-MOD.uvprojx (L280)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/USER/BMS-MOD.uvprojx#L280)：
   - `OCR_RVCT4`（IROM1，起始地址 `0x8010000`）大小由 `0x40000`（256KB）改为 **`0x30000`（192KB）**，与芯片扣除 64KB Bootloader 后的实际可用 App 空间保持严格一致，防止编译链接越界。

---

## 三、测试专用临时改动（正式发版前必须还原！）

> [!WARNING]
> 以下改动仅用于当前恒流 `0.5C` 均衡对比测试，**正式量产/对外发布前务必恢复原逻辑**！

- **位置**：[BmsCtrl.c (L2792-L2806)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/BmsCtrl.c#L2792-L2806)（`fnCalcLimitChgValue()` 单边充电限流分支）
- **改动内容**：为避免测试过程中代码阶梯限流导致充电电流变化，临时将以下 4 档充电限流全部改为 `g_Para.basic.BAT_AH * 5`（**0.5C**）：
  - `s_LimitlevelPos & 0x01`（单体 `> 3.50V`）：原 `BAT_AH * 2`（0.2C） → 临时改为 `BAT_AH * 5`（0.5C）
  - `s_LimitlevelPos & 0x02`（单体 `> 3.475V`）：原 `BAT_AH * 3`（0.3C） → 临时改为 `BAT_AH * 5`（0.5C）
  - `s_LimitlevelPos & 0x04`（单体 `> 3.46V`）：原 `BAT_AH * 4`（0.4C） → 临时改为 `BAT_AH * 5`（0.5C）
  - `g_Data.Sys.CellMin <= 2800`（单体 `<= 2.80V`）：原 `BAT_AH`（0.1C） → 临时改为 `BAT_AH * 5`（0.5C）
- **保留的安全底线**：禁充/禁放/待机/锁定/断路器断开时的限流归 `0` 逻辑，以及高低温降额逻辑均保持原样未动。

---

## 四、发布前核对清单（建议逐项确认）

- [ ] **确认压差门槛终值并同步注释**：[Pack.c (L795, L803)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L795-L803) 当前代码为 `u16BalDiff = 20`（20mV），但第 795 行注释仍写“25mV”，领导需求表中写的是“15mV”，定稿前需确认最终门槛值并更新注释。
- [ ] **确认双边中线分支是否需要同步 3.4V 门限**：目前放电态 3.4V 均放门限仅加在单边分支（[Pack.c L1036/L1053](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L1034-L1055)），若未来本固件需兼容带中线的双边系统，需同步补齐 [Pack.c L825](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L825) 和 [L890](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/Pack.c#L890)。
- [ ] **还原 0.5C 测试限流代码**：测试完成后将 [BmsCtrl.c (L2794-L2806)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/SYSTEM/BmsCtrl.c#L2794-L2806) 恢复为原 `0.2C / 0.3C / 0.4C / 0.1C` 阶梯限流。
- [ ] **确认工作 LED 闪烁周期**：确认 [gpio.c (L862)](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/HARDWARE/GPIO/gpio.c#L862) 的 `500ms` 闪烁是保留还是还原回 `1000ms`。
- [ ] **同步更新 `ModifyList.txt`**：正式定版后将下方精简日志补录至工程根目录 [ModifyList.txt](file:///d:/lsy/BCU/公版/EFS_BCU_V1.29.07%20-%201.26.06上增/ModifyList.txt)。

---

## 五、可直接用于 `ModifyList.txt` 的精简版本记录

```text
V1.29.07 //2026-12-02（基于 V1.29.06 修改）
一、主动均衡策略优化
	1、充电等待状态（WAIT_CHG_MODE）开启均衡电源使能，并纳入允许均衡工作模式。
	2、均衡状态机新增接触器吸合硬校验（4路充放电接触器至少吸合1路才允许运行均衡，全断开则强制退出空闲）。
	3、静置、充电、放电、充电等待、放电等待统一均衡压差门槛（当前设为20mV，待终版确认）。
	4、均放判断区分放电与非放电状态：非放电状态仅判断压差门槛；放电状态下需同时满足压差门槛且单体电压 >= 3.4V 才允许均放。
二、均衡时序参数调整
	1、常规均衡间隔与末端均衡间隔统一由 10s / 50s 调整为 3.8s（与 1.2s 回落时间合计 5s）。
	2、单轮均充/均放保持时长由 4s / 2.5s 统一调整为 15s。
三、均衡时长统计与上位机上报
	1、新增每颗电芯累计均充/均放时长统计（按BMU实际回报均衡状态位图每秒累加）。
	2、Modbus调试数据帧追加上送当前4路目标电芯累计均充/均放时长（寄存器 TempBuf[217..224]，32位小端，单位：秒）。
四、其他配置更新
	1、软件版本号更新为 V1.29.07。
	2、Keil工程 IROM1 分区大小由 0x40000 修正为 0x30000（适配 0x8010000 起始地址）。
	3、工作指示灯翻转周期由 1000ms 调整为 500ms。
	4、（测试临时改动，发版前需还原）充电末段阶梯限流与2.8V低压限流临时统一改为0.5C。
```
