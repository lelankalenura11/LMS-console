#pragma once
#include "report.hpp"
using namespace std;

class StudentAttendanceReport : public Report {
    string studentId;
    vector<CourseSummary> courseSummaries;
public:
    explicit StudentAttendanceReport(const string& studentId);
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
    void displayFor(class Student& student);
};

