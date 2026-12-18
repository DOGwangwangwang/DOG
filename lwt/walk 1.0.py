#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
=============================================================================
 真机版：行走指定距离（默认 2 米）—— 从仿真验证过的 walk_2m.py 移植
=============================================================================
 ⚠️ 这是控制真实机器狗的脚本！运行前务必：
    1. 把机器人放在空旷、平坦、无障碍的地面，四周无人
    2. 手边放着硬急停开关 / APP，随时准备拍停
    3. 已用 ping 确认下面的 ROBOT_IP 能通
    4. 先用极低速度、极短距离试跑，确认方向正确再加大

 相比仿真版的区别：
    - IP 指向真机（按连接方式选，见下方 ROBOT_IP）
    - 连接后先 setStandUp() 并等待进入 Motion 状态
    - 设置 setMotionCommandRate(50) 周期发指令
    - 到目标后速度归零 + setSitDown() 坐下 + 断开

 运行：
   D:\Python\python.exe walk_2m_真机.py            # 走 2 米
   D:\Python\python.exe walk_2m_真机.py 1.0        # 先试 1 米
=============================================================================
"""
import bpx_sdk
import socket
import sys
import time


def reserve_udp_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(('0.0.0.0', 0))
        return s.getsockname()[1]


# ===== 按你的物理连接方式选 IP =====
# RJ45 网线直连机器人网口        -> 10.21.20.1
# 电脑连机器人的 AP 热点          -> 10.21.40.1
# 机器人和电脑在同一 WiFi        -> 机器人配 Station 后分到的 IP
ROBOT_IP = '10.21.20.1'

# ===== 参数 =====
TARGET_M = float(sys.argv[1]) if len(sys.argv) > 1 else 2.0
SPEED = 0.2         # 真机首跑建议低速！0.2 m/s；确认可靠后再调大
CMD_RATE = 50        # 指令频率 Hz
TIMEOUT_S = 120
STAND_TIMEOUT_S = 10
RAW=0.4
RAW_TIME=3    # 拐弯持续时间 s；总转角 = 0.4 rad/s × 3.0 s = 1.2 rad   换算成角度：1.2 × (180/π) ≈ 68.8 度

print("=" * 64)
print(f" 真机行走：拐弯 {TARGET_M} 米后停车坐下   目标 IP={ROBOT_IP}")
print(" ⚠️ 确认：空旷地面 / 急停在手边 / 已 ping 通")
print("=" * 64)
ans = input("输入 yes 确认已做好安全检查并开始：").strip().lower()
if ans != 'yes':
    print("已取消。")
    raise SystemExit(0)

# ---- 连接 ----
ctrl = bpx_sdk.MotionLevelControl()
ctrl.setRobotIp(ROBOT_IP)
ctrl.setRobotStateUploadPort(reserve_udp_port())
ctrl.setRobotStateUploadRate(100)
ctrl.setTcpLocalPort(0)
ctrl.setMotionCommandRate(CMD_RATE)

print("\n[1] 连接机器人…")
if not ctrl.connect():
    print("连接未启动；请检查 IP 和网络（先 ping 通再运行）。")
    raise SystemExit(1)
deadline = time.monotonic() + 8
while not ctrl.isConnected() and time.monotonic() < deadline:
    time.sleep(0.02)
if not ctrl.isConnected():
    print("连接超时！ping 一下 IP，确认网线和机器人电源。")
    ctrl.disconnect()
    raise SystemExit(1)
print(f"    已连接 SN={ctrl.getRobotSerialNumber()} model={ctrl.getRobotModel()}")

# ---- 站立 ----
print("[2] 请求站立并等待进入 Motion 状态…")
ctrl.setWalk()
ctrl.setStandUp()
t0 = time.monotonic()
while time.monotonic() - t0 < STAND_TIMEOUT_S:
    state = ctrl.getCurrentMotionState()
    if state == bpx_sdk.MotionState.Motion:
        print(f"    已进入 Motion 状态（{state}）")
        break
    time.sleep(0.1)
else:
    print("等待站立超时！检查机器人是否已站起来、是否处于遥控模式。")
    ctrl.disconnect()
    raise SystemExit(1)

# ---- 读起始里程 ----
time.sleep(0.5)
odom = ctrl.getLegOdom()
start_x = odom['position'][0] if odom else 0.0
print(f"[3] 起始 x = {start_x:.3f} m，速度标志开启")
ctrl.setVelocityControlFlag(True)
time.sleep(0.1)

# ---- 周期发速度指令，直行 + 拐弯连贯执行 ----
print(f"[4] 前进中 {SPEED} m/s，目标 {TARGET_M} m ... 异常见急停！")
t0 = time.monotonic()
dist = 0.0
last_print = 0.0

try:
    # ========== 阶段1：直行 2m ==========
    print("[阶段1] 直行中...")
    while True:
        ctrl.setVelocity(SPEED, 0.0, 0.0)   # 必须周期持续发送
        time.sleep(1.0 / CMD_RATE)
        odom = ctrl.getLegOdom()

        if odom:
            dist = odom['position'][0] - start_x

        elapsed = time.monotonic() - t0
        if elapsed - last_print >= 2.0:
            print(f"已走 {dist:.3f} / {TARGET_M:.2f} m   t={elapsed:.1f}s")
            last_print = elapsed

        # 到达目标距离，进入拐弯阶段
        if dist >= TARGET_M:
            print(f"[5] 到达2m，实际 {dist:.3f} m，开始拐弯")
            break

        # 超时保护
        if elapsed > TIMEOUT_S:
            print(f"[5] 超时，实际 {dist:.3f} m，未达目标")
            ctrl.setVelocityControlFlag(False)
            ctrl.setVelocity(0.0, 0.0, 0.0)
            raise SystemExit(1)

    # ========== 阶段2：原地拐弯 ==========
    print("[阶段2] 拐弯中...")
    turn_start = time.monotonic()
    while True:
        # 原地转向：vx=0，只给角速度；想走圆弧就把 0.0 改成 0.15 左右的低速
        ctrl.setVelocity(0.2, 0.0, RAW)
        time.sleep(1.0 / CMD_RATE)

        turn_elapsed = time.monotonic() - turn_start
        if turn_elapsed >= RAW_TIME:
            print(f"[6] 拐弯完成，用时 {turn_elapsed:.2f}s")
            break

except KeyboardInterrupt:
    print("\n检测到 Ctrl+C 立即停车！")

# ---- 全部动作结束后，统一停车 + 坐下 ----
print("[7] 停车并收尾...")
ctrl.setVelocityControlFlag(False)
ctrl.setVelocity(0.0, 0.0, 0.0)
time.sleep(0.5)
ctrl.setSitDown()
time.sleep(1.0)
ctrl.disconnect()
print("完成。机器狗已停车坐下、连接已断开")