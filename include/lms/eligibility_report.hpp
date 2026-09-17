#pragma once
#include "report.hpp"
using namespace std;

class EligibilityReport : public Report {
    vector<Row> rows;
    double attendanceThreshold = 75.0;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};

