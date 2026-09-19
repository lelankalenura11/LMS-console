#include "enrollment_engine.hpp"
#include "timetable.hpp"
#include "student.hpp"
#include "course.hpp"
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <fstream>
#include <sstream>
using namespace std;

static const string ENROLLMENT_FILE = "data/enrollments.txt";

static void saveEnrollment(const string& courseCode, const string& studentIndex) {
    ofstream out(ENROLLMENT_FILE, ios::app);
    out << courseCode << "," << studentIndex << "\n";
    out.close();
}

static void removeEnrollment(const string& courseCode, const string& studentIndex) {
    ifstream in(ENROLLMENT_FILE);
    if (!in.is_open()) return;
    vector<string> lines;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string cc, si;
        if (getline(ss, cc, ',') && getline(ss, si)) {
            if (cc != courseCode || si != studentIndex) {
                lines.push_back(line);
            }
        }
    }
    in.close();
    ofstream out(ENROLLMENT_FILE);
    for (auto& l : lines) out << l << "\n";
    out.close();
}

void EnrollmentEngine::enrolStudent(Student& student, Course& course) {
    for (const auto* c : student.getEnrolledCourses()) {
        if (c == &course) return;
    }
    if (course.getCurrentEnrollment() >= course.getCapacity()) {
        throw CourseFullException("Course " + course.getCode() + " is full");
    }
    for (const auto* prereq : course.getPrerequisites()) {
        bool found = false;
        for (const auto* ec : student.getEnrolledCourses()) {
            if (ec == prereq) { found = true; break; }
        }
        if (!found) {
            throw PrerequisiteNotMetException(
                "Missing prerequisite: " + prereq->getCode() + " for " + course.getCode());
        }
    }
    for (const auto& slot : course.getTimetable()->getSlots()) {
        if (student.getTimetable()->hasClash(slot)) {
            throw TimetableClashException("Timetable clash detected for " + course.getCode());
        }
    }
    student.enrol(course);
    course.enrollStudent(student.getIndex());
    saveEnrollment(course.getCode(), student.getIndex());
}

void EnrollmentEngine::dropStudent(Student& student, Course& course) {
    student.drop(course);
    course.dropStudent(student.getIndex());
    removeEnrollment(course.getCode(), student.getIndex());
}

