#include "lecturer_course_report.hpp"
#include "lms.hpp"
#include "course.hpp"
#include "lecturer.hpp"
#include <fstream>
#include <iostream>
using namespace std;

void LecturerCourseReport::generate(LMS& lms) {
    rows.clear();
    auto courses = lms.courses.getAll();
    for (const Course* c : courses) {
        Row row;
        row.cells = {c->getCode(), c->getTitle(), c->getAssignedLecturer(),
                     to_string(c->getCurrentEnrollment()), to_string(c->getCapacity())};
        rows.push_back(row);
    }
}

void LecturerCourseReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Code,Title,Lecturer,Enrolled,Capacity\n";
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.cells.size(); ++i) {
            if (i > 0) file << ",";
            file << row.cells[i];
        }
        file << "\n";
    }
}

string LecturerCourseReport::title() const {
    return "Lecturer Course Report";
}

