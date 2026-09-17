#include "file_replay_capture.hpp"
#include <iostream>
#include <algorithm>
using namespace std;

FileReplayCapture::FileReplayCapture(const string& filename)
    : filename(filename), currentIndex(0) {}

void FileReplayCapture::beginSession() {
    file.open(filename);
    if (!file.is_open()) throw runtime_error("Cannot open replay file: " + filename);
    currentIndex = 0;
    cout << "File replay session started from: " << filename << "\n";
}

void FileReplayCapture::captureNext() {
    if (!file.is_open()) throw runtime_error("Session not started");
    string line;
    if (getline(file, line)) {
        cout << "Replayed: " << line << "\n";
        pendingEvents.push_back(line);
        currentIndex++;
    } else {
        throw runtime_error("No more events in replay file");
    }
}

void FileReplayCapture::endSession() {
    if (file.is_open()) file.close();
    cout << "File replay session ended, " << pendingEvents.size() << " events processed\n";
    pendingEvents.clear();
}

