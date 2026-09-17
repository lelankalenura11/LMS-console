#pragma once
#include <string>
#include <vector>
#include <ctime>
using namespace std;

class LMS;

struct Row {
    vector<string> cells;
    Row() = default;
    explicit Row(vector<string> c) : cells(move(c)) {}
};

struct CourseSummary {
    string code;
    string title;
    int enrolled;
    int capacity;
};

struct Entry {
    string day;
    string startTime;
    string endTime;
    string location;
    string courseCode;
};

enum class Period { DAILY, WEEKLY, MONTHLY };

class Report {
public:
    virtual void generate(LMS& lms) = 0;
    virtual void exportCSV(const string& path) = 0;
    virtual string title() const = 0;
    virtual ~Report() {}
};

