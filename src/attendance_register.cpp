#include "attendance_register.hpp"
#include <iostream>
#include <numeric>
using namespace std;

void AttendanceRegister::addSession(AttendanceSession session) {
    sessions.push_back(session);
}

void AttendanceRegister::addRecord(AttendanceRecord record) {
    records.push_back(record);
}

void AttendanceRegister::addCorrection(CorrectionEntry entry) {
    corrections.push_back(entry);
}

float AttendanceRegister::calculatePercentage() {
    if (records.empty()) return 0.0f;
    int present = 0;
    for (const auto& r : records) {
        if (r.getStatus() == "present") present++;
    }
    return (static_cast<float>(present) / static_cast<float>(records.size())) * 100.0f;
}

void AttendanceRegister::generateReport() {
    cout << "=== Attendance Register Report ===\n";
    cout << "Total sessions: " << sessions.size() << "\n";
    cout << "Total records: " << records.size() << "\n";
    cout << "Attendance percentage: " << calculatePercentage() << "%\n";
    cout << "Corrections: " << corrections.size() << "\n";
}

const vector<AttendanceSession>& AttendanceRegister::getSessions() const { return sessions; }
const vector<AttendanceRecord>& AttendanceRegister::getRecords() const { return records; }

