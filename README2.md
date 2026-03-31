# ODrive v3.x (STM32F405) 使用指南

## 硬件准备

### 所需材料
- ODrive v3.x 开发板（STM32F405RGT6）
- ST-Link V2 调试器
- SN65HVD232D CAN 收发器
- 杜邦线若干

### CAN 收发器接线

| STM32F405 (ODrive) | SN65HVD232D |
|--------------------|-------------|
| PB9 (TX)           | TXD (pin 1) |
| PB8 (RX)           | RXD (pin 4) |
| 3.3V               | VCC (pin 3) |
| GND                | GND (pin 2) |
| -                  | Rs (pin 8) → GND（高速模式必须） |

| SN65HVD232D        | 车辆 CAN 总线 |
|--------------------|--------------|
| CANH (pin 7)       | CAN H        |
| CANL (pin 6)       | CAN L        |

> **注意：** 不要额外接终端电阻，车辆总线两端已有 120Ω。

### ST-Link 接线

| ST-Link | ODrive SWD |
|---------|------------|
| SWDIO   | SWD_IO     |
| SWDCLK  | SWD_CLK    |
| GND     | GND        |
| 3.3V    | 3V3        |

---

## 环境安装

```bash
pip install platformio --break-system-packages
sudo apt-get install -y dfu-util
```

---

## 编译与烧录

### 选择车型

在 `platformio.ini` 的 `[env:odrive_v3]` 中修改 `build_flags`：

```ini
-DHW3     # HW3 横屏车型（默认）
-DHW4     # HW4 车型
-DLEGACY  # HW3 老款竖屏 Model S/X
```

### 编译

```bash
pio run -e odrive_v3
```

### 烧录

确保 ST-Link 已连接并透传到 Linux（VMware 用户：虚拟机 → 可移动设备 → ST-Link → 连接），然后：

```bash
pio run -e odrive_v3 --target upload
```

烧录成功输出：
```
** Programming Finished **
** Verified OK **
** Resetting Target **
```

> 固件写入 Flash，断电重启不丢失。

---

## 串口监视器

### 安装依赖

```bash
pip install pyserial --break-system-packages
```

### 启动监视器

```bash
python3 my_monitor.py
```

> 如果提示串口被占用，先释放：
> ```bash
> sudo fuser -k /dev/ttyACM0
> ```

### 日志说明

```
STM32 bxCAN ready @ 500k          # 启动成功
HW3Handler: FSD: 0, Profile: 1, Offset: 0
```

| 字段      | 说明 |
|-----------|------|
| `FSD`     | 0=未激活，1=已激活 |
| `Profile` | 速度配置文件（跟车距离拨杆决定） |
| `Offset`  | 速度偏移量（km/h） |

### FSD 激活方法

在车机 **Controls → Autopilot** 中打开 **Traffic Light and Stop Sign Control**，日志中 `FSD` 变为 `1` 即激活成功。

---

## 常见问题

| 问题 | 解决方法 |
|------|---------|
| `LIBUSB_ERROR_ACCESS` | `sudo chmod 666 /dev/ttyACM0` 或重新加载 udev 规则 |
| `target voltage may be too low` | ST-Link 的 3.3V 引脚接到 ODrive 的 3V3 |
| `init mode failed` | 检查 SWD 接线，确认 ODrive 供电正常 |
| 无串口输出 | CAN 总线未连接时不会有日志，接好总线后才有数据 |
