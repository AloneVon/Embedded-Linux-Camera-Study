# Embedded Video Surveillance Core: V4L2 & OpenCV

## 📖 项目简介 (Introduction)
本项目基于 **S5P6818** 嵌入式平台开发的安防监控系统的**核心功能模块复现与深度研究**。
主要目的是为了深入理解 Linux 下的视频流处理链路，从底层的 V4L2 驱动接口封装，到 TCP 网络传输协议的设计，最后在上位机通过 Qt 与 OpenCV 进行人脸识别。

通过将大系统拆解为独立模块，本项目重点验证了以下关键技术点：
* **Linux V4L2 驱动开发**：使用 `mmap` 零拷贝技术实现高效帧采集。
* **网络通信协议**：设计自定义帧头解决 TCP 粘包/拆包问题。
* **多线程并发**：分离采集、传输与计算任务，提升系统实时性。
* **计算机视觉集成**：Qt 界面与 OpenCV 算法的混合编程及色彩空间转换。

## 🛠 技术栈 (Tech Stack)
* **Hardware**: S5P6818 (ARM Cortex-A53) / PC
* **OS**: Embedded Linux / Ubuntu
* **Language**: C (Device Side), C++ (Host Side)
* **Libraries**: 
    * Device: Linux V4L2 API, Pthread
    * Host: Qt 5.x, OpenCV 4.x

## 📂 目录结构 (Directory Structure)
```text
├── device_capture/      # [下位机] V4L2 摄像头采集与 TCP 发送模块
│   ├── v4l2_driver.c    # V4L2 核心驱动封装 (mmap/ioctl)
│   └── video_sender.c   # Socket 发送线程实现
├── host_monitor/        # [上位机] Qt 显示与人脸识别模块
│   ├── main.cpp         # 程序入口
│   └── video_processor.cpp # OpenCV 图像解码与人脸检测
└── README.md