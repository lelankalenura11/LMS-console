#pragma once
#include "report.hpp"
#include <ctime>
using namespace std;

class LectureScheduleReport : public Report {
    Period period;
    vector<Entry> entries;
    time_t today;
public:
    LectureScheduleReport(Period period = Period::WEEKLY);
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};

