#include "eligibility_report.hpp"
#include "lms.hpp"
#include "course.hpp"
#include "student.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <map>
using namespace std;

void EligibilityReport::generate(LMS& lms) {
    rows.clear();

    // Map: "courseCode#studentIndex" -> pair<attendedCount, totalCount>
    map<string, pair<int, int>> attendanceMap;

    ifstream in("data/attendance.txt");
    if (!in.is_open()) {
        in.open("build/data/attendance.txt");
    }
    if (in.is_open()) {
        string line;
        while (getline(in, line)) {
            if (line.empty()) continue;
            istringstream ss(line);
            string cCode, studentIdx, timestamp, status, lecturerId;
            if (getline(ss, cCode, ',') &&
                getline(ss, studentIdx, ',') &&
                getline(ss, timestamp, ',') &&
                getline(ss, status, ',') &&
                getline(ss, lecturerId)) {
                
                string key = cCode + "#" + studentIdx;
                attendanceMap[key].second++; // total sessions
                if (status == "present" || status == "late") {
                    attendanceMap[key].first++; // attended sessions
                }
            }
        }
        in.close();
    }

    // Check eligibility for each enrolled student in each course
    auto courses = lms.courses.getAll();
    for (const auto* c : courses) {
        for (const auto& studentIdx : c->getEnrolledStudents()) {
            string key = c->getCode() + "#" + studentIdx;
            int present = attendanceMap[key].first;
            int total = attendanceMap[key].second;
            
            // If no sessions yet, default to 100% attendance
            double percentage = (total > 0) ? (static_cast<double>(present) / total) * 100.0 : 100.0;
            string status = (percentage >= attendanceThreshold) ? "Eligible" : "Ineligible";

            stringstream ss;
            ss << fixed << setprecision(1) << percentage << "%";

            Row row;
            row.cells = {
                c->getCode(),
                studentIdx,
                to_string(static_cast<int>(attendanceThreshold)) + "%",
                ss.str(),
                status
            };
            rows.push_back(row);
        }
    }
}

void EligibilityReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Course,Student,Threshold,Attendance,Status\n";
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

