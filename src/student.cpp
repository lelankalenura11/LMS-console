#include "student.hpp"
#include "course.hpp"
#include "timetable.hpp"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

using namespace std;

int Student::studentCounter = 0;

Student::Student(const string& name, const string& username, const string& password, int year)
    : User(username, password), name(name), year(year), timetable(nullptr) {
    index = "STU-" + to_string(++studentCounter);
    timetable = new Timetable();
}

void Student::showDashboard() {
    cout << "===== Student Dashboard =====\n";
    cout << "Name: " << name << " | Index: " << index << " | Year: " << year << "\n";
    cout << "Enrolled courses: " << enrolledCourses.size() << "\n";
    for (const Course* c : enrolledCourses) {
        cout << "  - " << c->getCode() << ": " << c->getTitle() << "\n";
    }
}

void Student::enrol(Course& course) {
    for (const Course* c : enrolledCourses) {
        if (c == &course) return;
    }
    enrolledCourses.push_back(&course);
    if (timetable && course.getTimetable()) {
        for (const auto& slot : course.getTimetable()->getSlots()) {
            timetable->addSlot(slot);
        }
    }
}

void Student::drop(Course& course) {
    enrolledCourses.erase(remove(enrolledCourses.begin(), enrolledCourses.end(), &course), enrolledCourses.end());
    if (timetable && course.getTimetable()) {
        for (const auto& slot : course.getTimetable()->getSlots()) {
            timetable->removeSlot(slot);
        }
    }
}

void Student::viewTimetable() {
    if (timetable) timetable->display();
}

Student::~Student() { delete timetable; }

const string& Student::getName() const { return name; }
const string& Student::getIndex() const { return index; }
int Student::getYear() const { return year; }
const vector<Course*>& Student::getEnrolledCourses() const { return enrolledCourses; }

Timetable* Student::getTimetable() const { return timetable; }

string Student::getKey() const { return username; }
string Student::toCSV() const {
    return "STU," + username + "," + password + "," + name + "," + index + "," + to_string(year);
}

Student* Student::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 6) return nullptr;
    Student* s = new Student(fields[3], fields[1], fields[2], stoi(fields[5]));
    s->index = fields[4];
    try {
        size_t dash = fields[4].find_last_of('-');
        if (dash != string::npos && dash + 1 < fields[4].size()) {
            int num = stoi(fields[4].substr(dash + 1));
            if (num > studentCounter) studentCounter = num;
        }
    } catch (...) {}
    return s;
}

ostream& operator<<(ostream& os, const Student& s) {
    os << "Student[" << s.name << ", " << s.index << ", Year " << s.year
       << ", Courses: " << s.enrolledCourses.size() << "]";
    return os;
}

