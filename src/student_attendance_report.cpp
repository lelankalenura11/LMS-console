#include "student_attendance_report.hpp"
#include "lms.hpp"
#include "student.hpp"
#include "course.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace std;

StudentAttendanceReport::StudentAttendanceReport(const string& studentId)
    : studentId(studentId) {}

void StudentAttendanceReport::generate(LMS& lms) {
    courseSummaries.clear();
    auto users = lms.users.getAll();
    Student* target = nullptr;
    for (auto* u : users) {
        if (dynamic_cast<Student*>(u) && u->getKey() == studentId) {
            target = static_cast<Student*>(u);
            break;
        }
    }
    if (!target) return;
    for (const auto* c : target->getEnrolledCourses()) {
        CourseSummary cs;
        cs.code = c->getCode();
        cs.title = c->getTitle();
        cs.enrolled = c->getCurrentEnrollment();
        cs.capacity = c->getCapacity();
        courseSummaries.push_back(cs);
    }
}

void StudentAttendanceReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Code,Title,Enrolled,Capacity\n";
    for (const auto& cs : courseSummaries) {
        file << cs.code << "," << cs.title << "," << cs.enrolled << "," << cs.capacity << "\n";
    }
}

string StudentAttendanceReport::title() const {
    return "Student Attendance Report - " + studentId;
}

void StudentAttendanceReport::displayFor(Student& /*student*/) {
    cout << title() << "\n";
    for (const auto& cs : courseSummaries) {
        cout << cs.code << " " << cs.title << " (" << cs.enrolled << "/" << cs.capacity << ")\n";
    }
}

