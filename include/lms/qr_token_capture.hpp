#pragma once
#include "attendance_capture.hpp"
#include <string>
#include <chrono>
#include <sstream>
#include <iomanip>
using namespace std;

class QRTokenCapture : public AttendanceCapture {
    string token;
    string sessionId;
public:
    string generateToken();
    void validateToken();
    void beginSession() override;
    void captureNext() override;
    void endSession() override;
    void setSessionId(const string& id) { sessionId = id; }
    const string& getToken() const { return token; }
};

