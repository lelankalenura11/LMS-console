#include "administrator.hpp"
#include <iostream>
#include <sstream>
#include <vector>
using namespace std;

Administrator::Administrator(const string& username, const string& password)
    : User(username, password) {}

void Administrator::showDashboard() {
    cout << "=== Administrator Dashboard ===\n";
    cout << "1. Manage Users\n2. Manage Courses\n3. Generate Reports\n4. Logout\n";
}

void Administrator::manageUsers() {
    cout << "Manage Users - list, add, remove users.\n";
}

void Administrator::manageCourses() {
    cout << "Manage Courses - list, add, remove courses.\n";
}

void Administrator::generateReports() {
    cout << "Generate Reports - select report type.\n";
}

Administrator::~Administrator() {}

string Administrator::getKey() const { return username; }
string Administrator::toCSV() const {
    return "ADMIN," + username + "," + password;
}

Administrator* Administrator::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 3) return nullptr;
    return new Administrator(fields[1], fields[2]);
}

ostream& operator<<(ostream& os, const Administrator& a) {
    os << "Administrator[" << a.username << "]";
    return os;
}
