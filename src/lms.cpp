#include "lms.hpp"
#include "student.hpp"
#include "lecturer.hpp"
#include "administrator.hpp"
#include "enrollment_engine.hpp"
#include <iostream>
#include <sstream>
#include <fstream>
using namespace std;

static const string ENROLLMENT_FILE = "data/enrollments.txt";

static void loadEnrollments(LMS& lms) {
    ifstream in(ENROLLMENT_FILE);
    if (!in.is_open()) return;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string courseCode, studentIndex;
        if (getline(ss, courseCode, ',') && getline(ss, studentIndex)) {
            Course* course = lms.courses.find(courseCode);
            if (!course) continue;
            for (auto* u : lms.users.getAll()) {
                if (auto* s = dynamic_cast<Student*>(u)) {
                    if (s->getIndex() == studentIndex) {
                        course->enrollStudent(studentIndex);
                        s->enrol(*course);
                        break;
                    }
                }
            }
        }
    }
    in.close();
}

LMS::LMS()
    : users("data/users.txt", [](const string& line) -> User* {
        istringstream ss(line);
        string type;
        getline(ss, type, ',');
        if (type == "STU") return Student::fromCSV(line);
        if (type == "LECT") return Lecturer::fromCSV(line);
        if (type == "ADMIN") return Administrator::fromCSV(line);
        return nullptr;
    }),
    courses("data/courses.txt", [](const string& line) -> Course* {
        istringstream ss(line);
        string type;
        getline(ss, type, ',');
        string subtype;
        getline(ss, subtype, ',');
        if (subtype == "LECT") return LectureCourse::fromCSV(line);
        if (subtype == "LAB") return LabCourse::fromCSV(line);
        if (subtype == "PROJ") return ProjectCourse::fromCSV(line);
        return Course::fromCSV(line);
    }) {}

LMS::~LMS() = default;

void LMS::loadData() {
    auto loadedUsers = users.load();
    for (auto* u : loadedUsers) {
        authEngine.registerUser(u);
    }
    courses.load();
    
    // Load enrollments after users and courses are loaded
    loadEnrollments(*this);
    
    cout << "Data loaded successfully.\n";
}

void LMS::saveData() {
    users.flushToFile();
    courses.flushToFile();
    cout << "Data saved successfully.\n";
}

