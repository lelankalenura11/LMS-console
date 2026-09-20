#pragma once
#include <string>
#include "attendance_capture.hpp"
using namespace std;

class AttendanceSession {
    string sessionId;
    string courseId;
    bool isOpen;
    int duration;
    AttendanceCapture* capture;
public:
    AttendanceSession(const string& sessionId, const string& courseId, AttendanceCapture* capture, int duration = 60);
    void open();
    void close();
    bool getIsOpen() const;
    const string& getSessionId() const;
    const string& getCourseId() const;
    AttendanceCapture* getCapture() const;
    void setCapture(AttendanceCapture* newCapture);
};

