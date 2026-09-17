#include "eligibility_report.hpp"
#include "lms.hpp"
#include "user.hpp"
#include "student.hpp"
#include "course.hpp"
#include <fstream>
#include <iostream>
using namespace std;

void EligibilityReport::generate(LMS& lms) {
    rows.clear();
    auto users = lms.users.getAll();
    auto courses = lms.courses.getAll();
    for (const auto* c : courses) {
        for (const auto& studentIdx : c->getEnrolledStudents()) {
            Row row;
            row.cells = {c->getCode(), studentIdx,
                         to_string(attendanceThreshold), "Eligible"};
            rows.push_back(row);
        }
    }
}

void EligibilityReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Course,Student,Threshold,Status\n";
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.cells.size(); ++i) {
            if (i > 0) file << ",";
            file << row.cells[i];
        }
        file << "\n";
    }
}

string EligibilityReport::title() const {
    return "Eligibility Report";
}

