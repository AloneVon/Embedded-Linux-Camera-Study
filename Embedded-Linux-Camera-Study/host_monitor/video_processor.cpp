#include <QImage>
#include <QDebug>
#include <opencv2/opencv.hpp>
#include <opencv2/imgproc.hpp>

// 模拟：这是在 Qt 线程中处理接收到的数据
// inputData: 从 Socket 接收到的完整 JPEG/YUYV 数据块
QImage process_video_stream(const std::vector<uchar>& inputData) {
    // 1. 解码：将内存数据解码为 OpenCV Mat 对象
    cv::Mat frame = cv::imdecode(inputData, cv::IMREAD_COLOR);
    if (frame.empty()) {
        return QImage();
    }

    // 2. 人脸检测 (加载 Haar 级联分类器)
    // 注意：实际项目中 classifier 应该在初始化时加载一次，不要每帧加载
    static cv::CascadeClassifier face_cascade;
    if (face_cascade.empty()) {
        face_cascade.load("haarcascade_frontalface_default.xml");
    }

    std::vector<cv::Rect> faces;
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY); // 转灰度提高检测速度
    
    // 多尺度检测
    face_cascade.detectMultiScale(gray, faces, 1.1, 3, 0, cv::Size(30, 30));

    // 3. 绘制人脸框
    for (size_t i = 0; i < faces.size(); i++) {
        cv::rectangle(frame, faces[i], cv::Scalar(255, 0, 0), 2);
        
        // TODO: 计算中心点偏差，准备发送给云台
        // int errX = (faces[i].x + faces[i].width/2) - frame.cols/2;
    }

    // 4. 格式转换：OpenCV (BGR) -> Qt (RGB)
    // 这一步是面试常问点：颜色空间如果不转，人脸会变蓝
    cv::cvtColor(frame, frame, cv::COLOR_BGR2RGB);

    // 构造 QImage，注意必须拷贝数据，否则 frame 析构后 QImage 数据会丢失
    QImage img((const uchar*)frame.data, frame.cols, frame.rows, frame.step, QImage::Format_RGB888);
    return img.copy(); // 深拷贝，确保安全
}