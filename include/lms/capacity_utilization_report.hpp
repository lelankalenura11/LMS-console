#pragma once
#include "report.hpp"

class CapacityUtilizationReport : public Report {
    vector<Row> rows;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};

