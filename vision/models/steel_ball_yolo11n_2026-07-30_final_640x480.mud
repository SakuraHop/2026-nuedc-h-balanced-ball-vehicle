[basic]
type = axmodel
model_npu = steel_ball_yolo11n_2026-07-30_final_640x480_npu.axmodel
model_vnpu = steel_ball_yolo11n_2026-07-30_final_640x480_vnpu.axmodel

[extra]
model_type = yolo11
type = detector
input_type = rgb
labels = individual_steel_ball
input_cache = true
output_cache = true
input_cache_flush = false
output_cache_inval = true
mean = 0,0,0
scale = 0.00392156862745098, 0.00392156862745098, 0.00392156862745098
