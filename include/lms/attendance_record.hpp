#pragma once
#include <string>
using namespace std;

class Student;

class AttendanceRecord {
    string recordId;
    Student* studentId;
    string timestamp;
    string status;
    string capturedBy;
public:
    AttendanceRecord(const string& recordId, Student* studentId,
                     const string& timestamp, const string& status, const string& capturedBy);
    const string& getRecordId() const;
    Student* getStudent() const;
    const string& getTimestamp() const;
    const string& getStatus() const;
    const string& getCapturedBy() const;
    string toCSV() const;
    static AttendanceRecord* fromCSV(const string& line, void* studentStore = nullptr);
};

