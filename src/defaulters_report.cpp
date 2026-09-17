#include "defaulters_report.hpp"
#include "lms.hpp"
#include "user.hpp"
#include "student.hpp"
#include "course.hpp"
#include <fstream>
#include <iostream>
using namespace std;

void DefaultersReport::generate(LMS& lms) {
    rows.clear();
    auto users = lms.users.getAll();
    for (const auto* u : users) {
        auto* s = dynamic_cast<Student*>(const_cast<User*>(u));
        if (!s) continue;
        for (const auto* c : s->getEnrolledCourses()) {
            Row row;
            row.cells = {s->getIndex(), c->getCode(), to_string(threshold), "Defaulter"};
            rows.push_back(row);
        }
    }
}

void DefaultersReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Student,Code,Threshold,Status\n";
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

