#pragma once
#include "report.hpp"

class DefaultersReport : public Report {
    vector<Row> rows;
    double threshold = 75.0;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};

