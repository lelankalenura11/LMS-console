#pragma once
#include "course.hpp"

class LectureCourse : public Course {
public:
    LectureCourse(const string& code, const string& title, int credits, int capacity);
    void calculateGrading() override;
    string toCSV() const override;
    static Course* fromCSV(const string& line);
};

