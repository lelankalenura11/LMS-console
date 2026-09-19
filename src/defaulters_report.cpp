#include "defaulters_report.hpp"
#include "lms.hpp"
#include "course.hpp"
#include "student.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <map>
using namespace std;

void DefaultersReport::generate(LMS& lms) {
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

    // Check all students and find any with attendance below threshold
    auto users = lms.users.getAll();
    for (const auto* u : users) {
        auto* s = dynamic_cast<Student*>(const_cast<User*>(u));
        if (!s) continue;

        for (const auto* c : s->getEnrolledCourses()) {
            string key = c->getCode() + "#" + s->getIndex();
            int present = attendanceMap[key].first;
            int total = attendanceMap[key].second;

            // Only report if sessions took place and attendance rate < threshold
            if (total > 0) {
                double percentage = (static_cast<double>(present) / total) * 100.0;
                if (percentage < threshold) {
                    stringstream ss;
                    ss << fixed << setprecision(1) << percentage << "%";

                    Row row;
                    row.cells = {
                        s->getIndex(),
                        c->getCode(),
                        to_string(static_cast<int>(threshold)) + "%",
                        ss.str(),
                        "Defaulter"
                    };
                    rows.push_back(row);
                }
            }
        }
    }
}

void DefaultersReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Student,CourseCode,Threshold,Attendance,Status\n";
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.cells.size(); ++i) {
            if (i > 0) file << ",";
            file << row.cells[i];
        }
        file << "\n";
    }
}

string DefaultersReport::title() const {
    return "Defaulters Report";
}

