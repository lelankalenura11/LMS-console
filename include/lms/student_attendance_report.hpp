#pragma once
#include "report.hpp"
#include <string>
#include <vector>
using namespace std;

class Student;

class StudentAttendanceReport : public Report {
    string studentId;
    vector<CourseSummary> courseSummaries;
    // Store attendance as flat strings: "courseCode|timestamp|status|lecturerId"
    vector<string> attendanceRecords;
public:
    explicit StudentAttendanceReport(const string& studentId);
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
    void displayFor(Student& student);
};