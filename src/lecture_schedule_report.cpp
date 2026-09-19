#include "lecture_schedule_report.hpp"
#include "lms.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include <fstream>
#include <ctime>
#include <iostream>
using namespace std;

LectureScheduleReport::LectureScheduleReport(Period period)
    : period(period), today(time(nullptr)) {}

void LectureScheduleReport::generate(LMS& lms) {
    entries.clear();
    auto courses = lms.courses.getAll();
    for (const Course* c : courses) {
        Timetable* tt = c->getTimetable();
        if (tt) {
            for (const auto& slot : tt->getSlots()) {
                Entry e;
                e.day = slot.getDay();
                e.startTime = slot.getStartTime();
                e.endTime = slot.getEndTime();
                e.location = slot.getLocation();
                e.courseCode = c->getCode();
                entries.push_back(e);
            }
        }
    }
}

void LectureScheduleReport::exportCSV(const string& path) {
    ofstream file(path);
    file << "Day,StartTime,EndTime,Location,CourseCode\n";
    for (const auto& e : entries) {
        file << e.day << "," << e.startTime << "," << e.endTime << "," << e.location << "," << e.courseCode << "\n";
    }
}

string LectureScheduleReport::title() const {
    return "Lecture Schedule Report";
}

