#include <iostream>

#include "Utility.h"
#include "opencv2/opencv.hpp"

inline double sqSum(double x, double y) {
    return (x * x) + (y * y);
}

inline double ptDist(cv::Point& a, cv::Point& b) {
    return sqSum(a.x - b.x, a.y - b.y);
}

inline cv::Point& closestPointFromVector(std::vector<cv::Point>& vec, cv::Point& pt) {
    return *std::max_element(vec.begin(), vec.end(), [&pt](cv::Point& a, cv::Point& b){ return ptDist(a, pt) > ptDist(b, pt); })._Ptr;
}

inline std::pair<cv::Point, std::vector<cv::Point>>& closestPointFromVector(std::vector<std::pair<cv::Point, std::vector<cv::Point>>>& vec, cv::Point& pt) {
    return *std::max_element(vec.begin(), vec.end(), [&pt](std::pair<cv::Point, std::vector<cv::Point>>& a, std::pair<cv::Point, std::vector<cv::Point>>& b){ return ptDist(a.first, pt) > ptDist(b.first, pt); })._Ptr;
}

// TODO: Just send the coordinates over the network to the server

int main() {
    cv::utils::logging::setLogLevel(cv::utils::logging::LogLevel::LOG_LEVEL_SILENT);
    // scanOpenCVVideoDevices(); cv::waitKey(); return 0;

    cv::VideoCapture camera("C:/dev/viewpoint/Viewer/resources/corners.mp4");
    if (!camera.isOpened()) {
        std::cout << "Camera is not opened!" << std::endl;
        return 0;
    }

    cv::Mat currentFrame, frameHSV, maskHue, maskSaturation, maskValue, maskAll;
    cv::Mat SE = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    std::vector<std::vector<cv::Point>> contours;
    std::vector<std::vector<cv::Point>> singlePolyWrapper(1);
    std::vector<std::pair<cv::Point, std::vector<cv::Point>>> filteredContoursWithCenters;
    std::vector<cv::Point> centers;

    const double downScalingFactor = 3;
    const int wdth = 1920 / downScalingFactor, hght = 1080 / downScalingFactor;
    const double minQuadArea = 420 / (downScalingFactor * downScalingFactor);

    while (camera.read(currentFrame)) {
        // Downscale the image
        cv::resize(currentFrame, currentFrame, cv::Size(wdth, hght));

        // Convert to HSV and separate the channels
        cv::cvtColor(currentFrame, frameHSV, cv::COLOR_BGR2HSV);
        std::vector<cv::Mat> channels(3);
        cv::split(frameHSV, channels);

        // Calculate the mask based on the three channels, threshold values calibrated for pink
        cv::inRange(channels[0], 295 / 2., 355 / 2., maskHue);
        cv::inRange(channels[1], 15 * 255 / 100., 40 * 255 / 100., maskSaturation);
        cv::inRange(channels[2], 55 * 255 / 100., 100 * 255 / 100., maskValue);
        cv::bitwise_and(maskHue, maskSaturation, maskAll);
        cv::bitwise_and(maskAll, maskValue, maskAll);

        // Smooth out the mask
        cv::medianBlur(maskAll, maskAll, 3);
        cv::morphologyEx(maskAll, maskAll, cv::MORPH_OPEN, SE);

        // Find contours in the mask
        cv::findContours(maskAll, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        filteredContoursWithCenters.clear();
        filteredContoursWithCenters.reserve(4);
        for (int i = 0; i < contours.size(); i++) {
            double arcLength = cv::arcLength(contours[i], true);
            double contourArea = cv::contourArea(contours[i]);

            // The larger the number, the further it is from a circle, the quads we want to locate are around 1.1 at most
            double antiCircleNess = arcLength * arcLength / (16 * contourArea);
            if (contourArea >= minQuadArea && antiCircleNess < 1.5) {
                // Approximate the filtered contours with quadriliterals
                cv::approxPolyN(contours[i], singlePolyWrapper[0], 4);
                // cv::drawContours(currentFrame, singlePolyWrapper, 0, cv::Scalar(0, 255, 0), 2);

                // Calculate center point for the contour
                cv::Moments momentum = cv::moments(contours[i], true);
                cv::Point centerPoint(momentum.m10 / momentum.m00, momentum.m01 / momentum.m00);
                centers.push_back(centerPoint);

                filteredContoursWithCenters.push_back({centerPoint, singlePolyWrapper[0]});
            }
        }

        // If we managed to filter out at least 4 quads...
        if (filteredContoursWithCenters.size() < 4) {
            cv::imshow("Frame", currentFrame);
            cv::imshow("Mask", maskAll);

            if (cv::waitKey(1) == 115) {
                cv::imwrite("C:/dev/viewpoint/Viewer/resources/savedframe.png", currentFrame);
            }
            continue;
        }

        //Calculate which quad is in which corner
        auto& tL = closestPointFromVector(filteredContoursWithCenters, cv::Point(0, 0));
        auto& tR = closestPointFromVector(filteredContoursWithCenters, cv::Point(wdth, 0));
        auto& bL = closestPointFromVector(filteredContoursWithCenters, cv::Point(0, hght));
        auto& bR = closestPointFromVector(filteredContoursWithCenters, cv::Point(wdth, hght));

        // cv::circle(currentFrame, tL.first, 3, cv::Scalar(0, 0, 255), cv::FILLED);
        // cv::circle(currentFrame, tR.first, 3, cv::Scalar(0, 255, 0), cv::FILLED);
        // cv::circle(currentFrame, bL.first, 3, cv::Scalar(255, 0, 0), cv::FILLED);
        // cv::circle(currentFrame, bR.first, 3, cv::Scalar(255, 0, 255), cv::FILLED);

        //Calculate which corner of each quad is the actual corner of the display
        cv::Point& topLeft = closestPointFromVector(tL.second, cv::Point(wdth, hght));
        cv::Point& topRight = closestPointFromVector(tR.second, cv::Point(0, hght));
        cv::Point& bottomLeft = closestPointFromVector(bL.second, cv::Point(wdth, 0));
        cv::Point& bottomRight = closestPointFromVector(bR.second, cv::Point(0, 0));

        cv::circle(currentFrame, topLeft, 3, cv::Scalar(0, 0, 255), cv::FILLED);
        cv::circle(currentFrame, topRight, 3, cv::Scalar(0, 255, 0), cv::FILLED);
        cv::circle(currentFrame, bottomLeft, 3, cv::Scalar(255, 0, 0), cv::FILLED);
        cv::circle(currentFrame, bottomRight, 3, cv::Scalar(255, 0, 255), cv::FILLED);

        cv::imshow("Frame", currentFrame);
        cv::imshow("Mask", maskAll);

        if (cv::waitKey(0) == 115) {
            cv::imwrite("C:/dev/viewpoint/Viewer/resources/savedframe.png", currentFrame);
        }
    }

    std::cout << "Feed over!" << std::endl;

    cv::waitKey();
    return 0;
}