#include "lms.hpp"
#include "student.hpp"
#include "lecturer.hpp"
#include "administrator.hpp"
#include <iostream>
#include <sstream>
using namespace std;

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
    cout << "Data loaded successfully.\n";
}

void LMS::saveData() {
    users.flushToFile();
    courses.flushToFile();
    cout << "Data saved successfully.\n";
}

