#pragma once
#include "attendance_capture.hpp"
#include <string>
#include <fstream>
#include <vector>
#include <stdexcept>
using namespace std;

class FileReplayCapture : public AttendanceCapture {
    string filename;
    ifstream file;
    vector<string> pendingEvents;
    size_t currentIndex;
public:
    explicit FileReplayCapture(const string& filename);
    void beginSession() override;
    void captureNext() override;
    void endSession() override;
};

