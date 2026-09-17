#include "enrollment_engine.hpp"
#include "timetable.hpp"
#include <vector>
#include <algorithm>
#include <stdexcept>
using namespace std;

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
}

void EnrollmentEngine::dropStudent(Student& student, Course& course) {
    student.drop(course);
    course.dropStudent(student.getIndex());
}

