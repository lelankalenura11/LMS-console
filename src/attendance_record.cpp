#include "attendance_record.hpp"
#include "student.hpp"
#include <sstream>
#include <vector>
#include <iostream>
using namespace std;

AttendanceRecord::AttendanceRecord(const string& recordId, Student* studentId,
    const string& timestamp, const string& status, const string& capturedBy)
    : recordId(recordId), studentId(studentId), timestamp(timestamp), status(status), capturedBy(capturedBy) {}

const string& AttendanceRecord::getRecordId() const { return recordId; }
Student* AttendanceRecord::getStudent() const { return studentId; }
const string& AttendanceRecord::getTimestamp() const { return timestamp; }
const string& AttendanceRecord::getStatus() const { return status; }
const string& AttendanceRecord::getCapturedBy() const { return capturedBy; }

string AttendanceRecord::toCSV() const {
    return "ATT_RECORD," + recordId + "," + (studentId ? studentId->getIndex() : "") + "," + timestamp + "," + status + "," + capturedBy;
}

AttendanceRecord* AttendanceRecord::fromCSV(const string& line, void* /*studentStore*/) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 6) return nullptr;
    return new AttendanceRecord(fields[1], nullptr, fields[3], fields[4], fields[5]);
}

