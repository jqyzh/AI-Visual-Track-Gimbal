import sensor, time
from pyb import UART  # 【新增】引入串口库

# 1. 串口初始化：使用串口 3 (引脚 P4=TX, P5=RX)，波特率 115200 必须和 STM32 一致
uart = UART(3, 115200)

# 2. 追踪参数设置
y_current_angle=135.0
x_current_angle = 135.0  # 初始角度设在 270 度的中点
Kp = 0.04              # 比例系数（灵敏度）。
                       # 如果追得太慢，调大它；如果来回抖动，调小它。
threshold_index = 0
thresholds = [
    (24, 66, -60, -18, -31, 32),  # 绿物料
    (30, 100, 15, 127, 15, 127),  # 红色
    (30, 100, -64, -8, -32, 32),  # 绿色
    (0, 30, 0, 64, -128, 0),      # 蓝色
]

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA) # 320x240
sensor.skip_frames(time=2000)
sensor.set_auto_gain(False)
sensor.set_auto_whitebal(False)
clock = time.clock()

while True:
    clock.tick()
    img = sensor.snapshot()
    
    # 寻找色块
    blobs = img.find_blobs([thresholds[threshold_index]], pixels_threshold=200, area_threshold=250, merge=True)
    
    if blobs:
        # 2. 找到画面中最大的那个色块
        max_blob = max(blobs, key=lambda b: b.pixels())
        
        # 绘图演示
        img.draw_rectangle(max_blob.rect())
        img.draw_cross(max_blob.cx(), max_blob.cy())
        
        # 3. 【核心逻辑】打包数据发送给 STM32
        # 我们发送 角度。注意：STM32 那边叫它 angle，本质是一样的。
        cx = max_blob.cx()
        cy = max_blob.cy()
        x_error = cx - 160 # 理想位置是 160
        y_error = cy - 120 # y的理想是120    
        x_current_angle += x_error * Kp
        y_current_angle += y_error * Kp
        
        if x_current_angle > 270: x_current_angle = 270 #防止角度过线
        if x_current_angle < 0:   x_current_angle = 0
        if y_current_angle > 270: y_current_angle = 270 #防止角度过线
        if y_current_angle < 0:   y_current_angle = 0
        
        x_angle_int = int(x_current_angle)   #转整数进行位操作
        y_angle_int = int(y_current_angle)
        
        # 构造 4 字节数据包：[帧头0xAA, 高8位, 低8位, 校验和]
        x_high_byte = (x_angle_int >> 8) & 0xFF
        x_low_byte = x_angle_int & 0xFF
        y_high_byte = (y_angle_int >> 8) & 0xFF
        y_low_byte = y_angle_int & 0xFF
        checksum = (0xAA + x_high_byte + x_low_byte+ y_high_byte + y_low_byte) & 0xFF # 简单的求和校验
        
        # 发送二进制流（千万不要发字符串！）
        uart.write(bytearray([0xAA, x_high_byte, x_low_byte,y_high_byte, y_low_byte, checksum]))
        
        # 在终端打印，方便你自己核对
        print(f"""发送坐标 x_angle: {x_current_angle},y_angle: {y_current_angle}""")
        
    else:
        # 如果没找到，可以发一个特殊值或者不发
        pass
        
    # print(clock.fps())