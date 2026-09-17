#include "capacity_utilization_report.hpp"
#include "lms.hpp"
#include "course.hpp"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace std;

void CapacityUtilizationReport::generate(LMS& lms) {
    rows.clear();
    auto courses = lms.courses.getAll();
    for (const auto* c : courses) {
        Row row;
        double util = c->getCapacity() > 0
            ? (static_cast<double>(c->getCurrentEnrollment()) / c->getCapacity()) * 100.0
            : 0.0;
        row.cells = {c->getCode(), c->getTitle(),
                     to_string(c->getCurrentEnrollment()),
                     to_string(c->getCapacity()),
                     to_string(util) + "%"};
        rows.push_back(row);
    }
}

void CapacityUtilizationReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Code,Title,Enrolled,Capacity,Utilization\n";
    for (const auto& row : rows) {
        for (size_t i = 0; i < row.cells.size(); ++i) {
            if (i > 0) file << ",";
            file << row.cells[i];
        }
        file << "\n";
    }
}

string CapacityUtilizationReport::title() const {
    return "Capacity Utilization Report";
}

