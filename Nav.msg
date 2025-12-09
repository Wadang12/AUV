# Nav.msg

Header header  # 标准消息头

# 基站光点坐标
float32[] light_x  # 基站光点X坐标
float32[] light_y  # 埐站光点Y坐标

# 距离和角度
float32 dist_v  # 垂直距离
float32 dist_h  # 水平距离
float32 angle_elev  # 高度角
float32 angle_azim  # 方位角

# 三轴角度
float32 roll
float32 pitch
float32 yaw

# 高度和深度
float32 alt  # 高度
float32 depth  # 深度

