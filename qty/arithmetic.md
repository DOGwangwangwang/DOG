       run\_move\_stage：关节平滑过渡运动函数

代码：

def run\_move\_stage(joint\_level\_control, start\_pos, target\_pos, duration, next\_status\_print):
    status\_print\_period = 0.2

     start = time.monotonic()

     cmd\_pos = \[e.0] \* bpx\_sdk.JOINT\_COUNT

这是整个关节级控制里实现 “平滑动作”的核心函数，作用是：让所有关节在指定时间内，从起始角度匀速、平滑地运动到目标角度。

参数说明：

•	start\_pos：运动开始时所有关节的角度

•	target\_pos：运动结束时所有关节的目标角度

•	duration：整个运动过程的总时长（单位：秒）

•	next\_status\_print：继承上一个阶段的打印时间点，保证打印节奏不中断

&#x20;    **线性插值（Lerp）算法:**





&#x20;while True:

&#x20;         elapsed = time.monotonic() - start

&#x20;         alpha = min(elapsed / duration, 1.0)

&#x20;         for i in range(bpx\_sdk.JoINT\_coUNT):

&#x20;                cmd\_pos\[i] = start\_pos\[i] + alpha \* (target\_pos\[i] - start\_pos\[i])





1\.	elapsed：计算从运动开始到现在经过了多少秒。

2\.	alpha：运动进度系数，范围是 0 \~ 1。

•	刚开始时 elapsed=0，alpha=0，对应起始位置

•	时间过半时 alpha=0.5，对应运动到一半的位置

•	时间到了 duration 时 alpha=1，到达目标位置

•	用 min(..., 1.0) 防止超时后系数超过 1

3\.	循环每个关节，计算当前时刻的目标角度：

&#x20;             当前角度=起始角度+进度×(目标角度-起始角度)

这样所有关节会同步、匀速地从起点运动到终点，动作不会卡顿。

只是对此函数的定义，方便后续调用

### &#x20;        目标姿态与控制增益参数

代码：



first\_target\_pos = make\_leg\_target(0.0, 0.8, -1.8)

second\_target\_pos = make\_leg\_target(0.0, 1.2, -2.7)

kp = \[100.0] \* bpx\_sdk.JoINT\_coUNT

kd = \[2.0] \* bpx\_sdk.J0INT\_cOUNT

vel = \[0.0] \* bpx\_sdk.J0INT\_cOUNT

tff = \[0.0] \* bpx\_sdk.JOINT\_cOUNT



**两组目标姿态**

first\_target\_pos：第一组目标姿态，髋侧摆 0、髋关节 0.8rad、膝关节-1.8rad，对应半蹲/低站立姿态

second\_target\_pos：第二组目标姿态，弯曲角度更大，对应更深的蹲下姿态

**关节控制增益（核心控制参数）**

这四个参数是关节伺服控制的核心，每个关节可单独配置，这里给所有关节设置了统一值：

	kp：比例增益，简单理解就是（位置偏差越大，输出力矩越大）。数值越大关节越 “硬”，越能紧跟目标位置；数值过大会引发震荡。

	kd：微分增益，也就是阻尼项，用来抑制关节震荡，让运动更平稳。kd取值过小（阻尼过小）容易出现震荡，过大会出现顿挫、卡顿感

	vel：速度前馈，目标速度指令，这里填 0，只使用纯位置控制。单位rad/s，和目标姿态里关节角度的单位 `rad` 是配套的

	tff：力矩前馈，通常用来补偿重力、摩擦力，这里填 0，不额外叠加前馈力矩。

&#x20;        当对运动平顺性、低速跟随性要求高时，需要摩擦前馈；快速蹲起、行走、跑跳这类动态动作中，需要加入惯性前馈（属于力矩前馈的一种）；如果机器人末端 / 腿部承载了固定重物，或有持续的外力作用，需要用前馈力矩补偿这个外负载。

这组参数就是机器人关节PD闭环控制的核心参数，决定了关节跟随目标角度的响应速度和稳定性。

