#pragma once
#include <string>
using namespace std;

class AttendanceCapture {
public:
    virtual void beginSession() = 0;
    virtual void captureNext() = 0;
    virtual void endSession() = 0;
    virtual ~AttendanceCapture() {}
};

