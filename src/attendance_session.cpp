#include "attendance_session.hpp"
#include <iostream>
using namespace std;

AttendanceSession::AttendanceSession(const string& sessionId, const string& courseId, AttendanceCapture* capture, int duration)
    : sessionId(sessionId), courseId(courseId), isOpen(false), duration(duration), capture(capture) {}

void AttendanceSession::open() {
    isOpen = true;
    if (capture) capture->beginSession();
    cout << "Session " << sessionId << " opened for course " << courseId << "\n";
}

void AttendanceSession::close() {
    if (capture) capture->endSession();
    isOpen = false;
    cout << "Session " << sessionId << " closed\n";
}

bool AttendanceSession::getIsOpen() const { return isOpen; }
const string& AttendanceSession::getSessionId() const { return sessionId; }
const string& AttendanceSession::getCourseId() const { return courseId; }
AttendanceCapture* AttendanceSession::getCapture() const { return capture; }
void AttendanceSession::setCapture(AttendanceCapture* newCapture) { capture = newCapture; }

