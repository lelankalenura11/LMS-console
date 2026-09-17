#include "course.hpp"
#include "timetable.hpp"
#include <iostream>
#include <algorithm>
#include <sstream>
using namespace std;

Course::Course(const string& code, const string& title, int credits, int capacity)
    : code(code), title(title), credits(credits), capacity(capacity), timetable(nullptr) {
    timetable = new Timetable();
}

void Course::calculateGrading() {}

string Course::getCode() const { return code; }
int Course::getCredits() const { return credits; }
int Course::getCapacity() const { return capacity; }

Course::~Course() { delete timetable; }

void Course::addPrerequisite(Course* course) {
    prerequisites.push_back(course);
}

const vector<Course*>& Course::getPrerequisites() const { return prerequisites; }

const string& Course::getTitle() const { return title; }

const string& Course::getAssignedLecturer() const { return assigned_lecturer; }

void Course::setAssignedLecturer(const string& id) { assigned_lecturer = id; }

Timetable* Course::getTimetable() const { return timetable; }

void Course::enrollStudent(const string& studentIndex) {
    enrolledStudents.push_back(studentIndex);
}

void Course::dropStudent(const string& studentIndex) {
    auto it = find(enrolledStudents.begin(), enrolledStudents.end(), studentIndex);
    if (it != enrolledStudents.end()) enrolledStudents.erase(it);
}

const vector<string>& Course::getEnrolledStudents() const { return enrolledStudents; }

int Course::getCurrentEnrollment() const { return static_cast<int>(enrolledStudents.size()); }

string Course::getKey() const { return code; }
string Course::toCSV() const {
    return "COURSE," + code + "," + title + "," + to_string(credits) + "," + to_string(capacity) + "," + assigned_lecturer;
}

Course* Course::fromCSV(const string& /*line*/) {
    return nullptr;
}

LectureCourse::LectureCourse(const string& code, const string& title, int credits, int capacity)
    : Course(code, title, credits, capacity) {}

void LectureCourse::calculateGrading() {
    cout << "LectureCourse grading: 40% Midterm + 60% Final Exam\n";
}

string LectureCourse::toCSV() const {
    return "COURSE,LECT," + code + "," + title + "," + to_string(credits) + "," + to_string(capacity) + "," + assigned_lecturer;
}

Course* LectureCourse::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 7) return nullptr;
    Course* c = new LectureCourse(fields[2], fields[3], stoi(fields[4]), stoi(fields[5]));
    c->setAssignedLecturer(fields[6]);
    return c;
}

LabCourse::LabCourse(const string& code, const string& title, int credits, int capacity)
    : Course(code, title, credits, capacity) {}

void LabCourse::calculateGrading() {
    cout << "LabCourse grading: 30% Lab Practical + 30% Lab Report + 40% Final Exam\n";
}

string LabCourse::toCSV() const {
    return "COURSE,LAB," + code + "," + title + "," + to_string(credits) + "," + to_string(capacity) + "," + assigned_lecturer;
}

Course* LabCourse::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 7) return nullptr;
    Course* c = new LabCourse(fields[2], fields[3], stoi(fields[4]), stoi(fields[5]));
    c->setAssignedLecturer(fields[6]);
    return c;
}

ProjectCourse::ProjectCourse(const string& code, const string& title, int credits, int capacity)
    : Course(code, title, credits, capacity) {}

void ProjectCourse::calculateGrading() {
    cout << "ProjectCourse grading: 20% Proposal + 50% Final Project + 30% Presentation\n";
}

string ProjectCourse::toCSV() const {
    return "COURSE,PROJ," + code + "," + title + "," + to_string(credits) + "," + to_string(capacity) + "," + assigned_lecturer;
}

Course* ProjectCourse::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 7) return nullptr;
    Course* c = new ProjectCourse(fields[2], fields[3], stoi(fields[4]), stoi(fields[5]));
    c->setAssignedLecturer(fields[6]);
    return c;
}

ostream& operator<<(ostream& os, const Course& c) {
    os << "Course[" << c.code << ": " << c.title << ", " << c.credits << " credits, "
       << c.getCurrentEnrollment() << "/" << c.capacity << " enrolled]";
    return os;
}

