#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>

// 定义缓冲区结构体
struct VideoBuffer {
    void   *start;  // 映射到用户空间的地址
    size_t length;  // 缓冲区长度
};

struct VideoBuffer *buffers = NULL;
unsigned int n_buffers = 0;

// 打开并配置摄像头
int camera_init(const char *dev_name, int *width, int *height) {
    int fd = open(dev_name, O_RDWR | O_NONBLOCK, 0);
    if (fd < 0) {
        perror("Open camera failed");
        return -1;
    }

    // 1. 设置像素格式
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = *width;
    fmt.fmt.pix.height = *height;
    // 重点：嵌入式常用 YUYV 格式，节省带宽
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; 
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;

    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) {
        perror("Set format failed");
        return -1;
    }

    // 2. 申请内核缓冲区 (Request Buffers)
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4; // 申请4帧缓冲，形成队列缓冲
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP; // 关键点：使用 MMAP 零拷贝

    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) {
        perror("Request buffers failed");
        return -1;
    }

    // 3. 内存映射 (MMAP)
    buffers = calloc(req.count, sizeof(*buffers));
    for (n_buffers = 0; n_buffers < req.count; ++n_buffers) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = n_buffers;

        // 查询缓冲信息（物理地址偏移等）
        ioctl(fd, VIDIOC_QUERYBUF, &buf);

        buffers[n_buffers].length = buf.length;
        // 映射：将内核空间地址映射到用户空间，避免 read() 的数据拷贝
        buffers[n_buffers].start = mmap(NULL, buf.length,
                                      PROT_READ | PROT_WRITE,
                                      MAP_SHARED, fd, buf.m.offset);
        
        // 将缓冲区放入采集队列
        ioctl(fd, VIDIOC_QBUF, &buf);
    }

    // 4. 开启视频流
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ioctl(fd, VIDIOC_STREAMON, &type);

    return fd;
}

// 获取一帧数据
int get_frame(int fd, void **data_ptr, size_t *size) {
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    // 从队列取出完成采集的缓冲区 (DQBUF)
    if (ioctl(fd, VIDIOC_DQBUF, &buf) == -1) {
        return -1; // 还没准备好或出错
    }

    *data_ptr = buffers[buf.index].start;
    *size = buf.bytesused;

    return buf.index; // 返回索引，以便后续放回队列
}

// 释放缓冲区 (处理完数据后必须调用)
void release_frame(int fd, int index) {
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = index;

    // 将缓冲区重新放入队列 (QBUF)
    ioctl(fd, VIDIOC_QBUF, &buf);
}