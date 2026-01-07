#include "Utility.h"

#include "opencv2/opencv.hpp"

int scanOpenCVVideoDevices() {
    bool isWorking = true;
    int devPort = 0;
    while (isWorking && devPort < 5) {
        cv::VideoCapture camera(devPort);
        if (!camera.isOpened()) {
            //isWorking = false;
            std::cout << "Port " << devPort << " is not working." << std::endl;
        } else {
            double wdth = camera.get(cv::CAP_PROP_FRAME_WIDTH);
            double hght = camera.get(cv::CAP_PROP_FRAME_HEIGHT);
            double fps = camera.get(cv::CAP_PROP_FPS);
            cv::Mat img;
            bool isReading = camera.read(img);
            if (isReading) {
                std::cout << "Port (" << devPort << ") is working and reads images (" << wdth << "x" << hght << ") at (" << fps << ") FPS" << std::endl;
                cv::imshow(std::to_string(devPort), img);
            } else {
                std::cout << "Port (" << devPort << ") is present for camera (" << wdth << "x" << hght << "), but does not read" << std::endl;
            }
        }
        devPort += 1;
    }

    return 0;
}