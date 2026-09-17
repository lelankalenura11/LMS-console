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
    cout << "=== Student Dashboard ===\n";
    cout << "Name: " << name << " | Index: " << index << " | Year: " << year << "\n";
    cout << "Enrolled courses: " << enrolledCourses.size() << "\n";
    for (const auto* c : enrolledCourses)
        cout << "  - " << c->getCode() << ": " << c->getTitle() << "\n";
}

void Student::enrol(Course& course) {
    for (const auto* c : enrolledCourses) {
        if (c == &course) return;
    }
    enrolledCourses.push_back(&course);
}

void Student::drop(Course& course) {
    auto it = find(enrolledCourses.begin(), enrolledCourses.end(), &course);
    if (it != enrolledCourses.end()) enrolledCourses.erase(it);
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
    return s;
}

ostream& operator<<(ostream& os, const Student& s) {
    os << "Student[" << s.name << ", " << s.index << ", Year " << s.year
       << ", Courses: " << s.enrolledCourses.size() << "]";
    return os;
}

