#include "student_attendance_report.hpp"
#include "lms.hpp"
#include "student.hpp"
#include "course.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace std;

StudentAttendanceReport::StudentAttendanceReport(const string& studentId)
    : studentId(studentId) {}

void StudentAttendanceReport::generate(LMS& lms) {
    courseSummaries.clear();
    attendanceRecords.clear();
    
    auto users = lms.users.getAll();
    Student* target = nullptr;
    for (auto* u : users) {
        if (auto* s = dynamic_cast<Student*>(u)) {
            if (s->getIndex() == studentId) {
                target = s;
                break;
            }
        }
    }
    if (!target) return;
    
    // Load enrolled courses
    for (const auto* c : target->getEnrolledCourses()) {
        CourseSummary cs;
        cs.code = c->getCode();
        cs.title = c->getTitle();
        cs.enrolled = c->getCurrentEnrollment();
        cs.capacity = c->getCapacity();
        courseSummaries.push_back(cs);
    }
    
    // Load attendance records from file
    ifstream in("data/attendance.txt");
    if (!in.is_open()) {
        in.open("build/data/attendance.txt");
    }
    if (!in.is_open()) return;
    
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string cCode, studentIndex, timestamp, status, lecturerId;
        if (getline(ss, cCode, ',') && 
            getline(ss, studentIndex, ',') && 
            studentIndex == studentId &&
            getline(ss, timestamp, ',') && 
            getline(ss, status, ',') && 
            getline(ss, lecturerId)) {
            // Store as flat string with pipe separators
            string record = cCode + "|" + timestamp + "|" + status + "|" + lecturerId;
            attendanceRecords.push_back(record);
        }
    }
    in.close();
}

void StudentAttendanceReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Course Code,Course Title,Timestamp,Status,Lecturer ID\n";
    for (const auto& rec : attendanceRecords) {
        istringstream ss(rec);
        string cCode, timestamp, status, lecturerId;
        getline(ss, cCode, '|');
        getline(ss, timestamp, '|');
        getline(ss, status, '|');
        getline(ss, lecturerId);
        string courseTitle = "";
        for (const auto& cs : courseSummaries) {
            if (cs.code == cCode) {
                courseTitle = cs.title;
                break;
            }
        }
        file << cCode << "," << courseTitle << "," << timestamp << "," << status << "," << lecturerId << "\n";
    }
}

string StudentAttendanceReport::title() const {
    return "Student Attendance Report - " + studentId;
}

void StudentAttendanceReport::displayFor(Student& /*student*/) {
    cout << title() << "\n";
    if (attendanceRecords.empty()) {
        cout << "No attendance records found.\n";
        return;
    }
    for (const auto& rec : attendanceRecords) {
        istringstream ss(rec);
        string cCode, timestamp, status, lecturerId;
        getline(ss, cCode, '|');
        getline(ss, timestamp, '|');
        getline(ss, status, '|');
        getline(ss, lecturerId);
        string courseTitle = "";
        for (const auto& cs : courseSummaries) {
            if (cs.code == cCode) {
                courseTitle = cs.title;
                break;
            }
        }
        cout << "  " << cCode << " (" << courseTitle << ") - " << timestamp << " - " << status << " (Lecturer: " << lecturerId << ")\n";
    }
}