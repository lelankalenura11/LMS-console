#include "lecturer_workload_report.hpp"
#include "lms.hpp"
#include "lecturer.hpp"
#include "course.hpp"
#include <fstream>
#include <map>
#include <string>
using namespace std;

void LecturerWorkloadReport::generate(LMS& lms) {
    rows.clear();
    map<string, int> workload;
    auto courses = lms.courses.getAll();
    for (const Course* c : courses) {
        const string& lid = c->getAssignedLecturer();
        workload[lid] += c->getCredits();
    }
    for (const auto& kv : workload) {
        Row row;
        row.cells = {kv.first, to_string(kv.second)};
        rows.push_back(row);
    }
}

void LecturerWorkloadReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "LecturerID,TotalCredits\n";
    for (const Row& row : rows) {
        file << row.cells[0] << "," << row.cells[1] << "\n";
    }
}

string LecturerWorkloadReport::title() const {
    return "Lecturer Workload Report";
}

