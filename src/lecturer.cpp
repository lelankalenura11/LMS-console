#include "lecturer.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include "lms.hpp"
#include "student.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
using namespace std;

Lecturer::Lecturer(const string& name, const string& username, const string& password)
    : User(username, password), name(name) {
    lecturerId = "LECT-" + to_string(++lecturerCounter);
}

void Lecturer::showDashboard() {
    cout << "===== Lecturer Dashboard =====\n";
    cout << "Name: " << name << " | ID: " << lecturerId << "\n";
    cout << "Taught courses: " << taughtCourses.size() << "\n";
}

void Lecturer::viewEnrolmentList(Course& course, LMS& lms) {
    cout << "\n=== Enrolment List for " << course.getCode() << ": " << course.getTitle() << " ===\n";
    cout << "Credits: " << course.getCredits() << " | Capacity: " << course.getCapacity() << "\n";
    cout << "Enrolled: " << course.getCurrentEnrollment() << "/" << course.getCapacity() << " students\n";
    
    auto enrolled = course.getEnrolledStudents();
    if (enrolled.empty()) {
        cout << "No students enrolled.\n";
        return;
    }
    
    cout << "\n--- Enrolled Students ---\n";
    for (size_t i = 0; i < enrolled.size(); i++) {
        cout << i + 1 << ". " << enrolled[i];
        // Look up student name from LMS
        for (auto* u : lms.users.getAll()) {
            if (auto* s = dynamic_cast<Student*>(u)) {
                if (s->getIndex() == enrolled[i]) {
                    cout << " - " << s->getName();
                    break;
                }
            }
        }
        cout << "\n";
    }
}

void Lecturer::openAttendanceSession(TimeSlot slot) {
    cout << "Opening attendance session for " << slot.getDay() << " " << slot.getStartTime() << "\n";
}

Lecturer::~Lecturer() {}

const string& Lecturer::getName() const { return name; }
const string& Lecturer::getLecturerId() const { return lecturerId; }

int Lecturer::lecturerCounter = 0;

string Lecturer::getKey() const { return username; }
string Lecturer::toCSV() const {
    return "LECT," + username + "," + password + "," + name + "," + lecturerId;
}

Lecturer* Lecturer::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 5) return nullptr;
    Lecturer* l = new Lecturer(fields[3], fields[1], fields[2]);
    l->lecturerId = fields[4];
    try {
        size_t dash = fields[4].find_last_of('-');
        if (dash != string::npos && dash + 1 < fields[4].size()) {
            int num = stoi(fields[4].substr(dash + 1));
            if (num > lecturerCounter) lecturerCounter = num;
        }
    } catch (...) {}
    return l;
}

ostream& operator<<(ostream& os, const Lecturer& l) {
    os << "Lecturer[" << l.name << ", " << l.lecturerId << "]";
    return os;
}

