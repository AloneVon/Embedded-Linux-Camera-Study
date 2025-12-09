#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <stdio.h>

// 自定义协议头，解决 TCP 粘包问题
typedef struct {
    unsigned int magic;  // 魔数，用于校验 (如 0x88998899)
    unsigned int len;    // 数据体长度
} PacketHeader;

void send_frame(int sock_fd, void *data, unsigned int len) {
    PacketHeader header;
    header.magic = 0x88998899;
    header.len = len;

    // 1. 发送包头 (Head)
    // 确保接收端知道接下来要读多少字节
    if (send(sock_fd, &header, sizeof(header), 0) < 0) {
        perror("Send header failed");
        return;
    }

    // 2. 发送包体 (Body - 图像数据)
    // 循环发送，确保大数据量完整传输
    unsigned int sent = 0;
    char *ptr = (char *)data;
    while (sent < len) {
        int ret = send(sock_fd, ptr + sent, len - sent, 0);
        if (ret < 0) break;
        sent += ret;
    }
}