#pragma once
#include <string>
#include <vector>
#include <memory>
#include "attendance_session.hpp"
#include "attendance_record.hpp"
#include "correction_entry.hpp"
using namespace std;

class AttendanceRegister {
    vector<AttendanceSession> sessions;
    vector<AttendanceRecord> records;
    vector<CorrectionEntry> corrections;
public:
    void addSession(AttendanceSession session);
    void addRecord(AttendanceRecord record);
    void addCorrection(CorrectionEntry entry);
    float calculatePercentage();
    void generateReport();
    const vector<AttendanceSession>& getSessions() const;
    const vector<AttendanceRecord>& getRecords() const;
};

