#include "administrator.hpp"
#include "lms.hpp"
#include "student.hpp"
#include "lecturer.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include "report.hpp"
#include "student_attendance_report.hpp"
#include "lecturer_course_report.hpp"
#include "lecturer_workload_report.hpp"
#include "lecture_schedule_report.hpp"
#include "eligibility_report.hpp"
#include "defaulters_report.hpp"
#include "capacity_utilization_report.hpp"
#include <iostream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <memory>
#include <fstream>
using namespace std;

static void saveCourseTimetable(Course* course) {
    ifstream in("data/timetables.txt");
    vector<string> otherLines;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        string code = line.substr(0, line.find(','));
        if (code != course->getCode()) otherLines.push_back(line);
    }
    in.close();
    ofstream out("data/timetables.txt");
    for (auto& l : otherLines) out << l << "\n";
    auto slots = course->getTimetable()->getSlots();
    for (const auto& s : slots) {
        out << course->getCode() << "," << s.getDay() << "," << s.getStartTime() << ","
            << s.getEndTime() << "," << s.getLocation() << "\n";
    }
    out.close();
}

static void loadCourseTimetable(Course* course) {
    ifstream in("data/timetables.txt");
    if (!in.is_open()) return;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string code, day, startTime, endTime, location;
        if (getline(ss, code, ',') && code == course->getCode() &&
            getline(ss, day, ',') && getline(ss, startTime, ',') &&
            getline(ss, endTime, ',') && getline(ss, location)) {
            course->getTimetable()->addSlot(TimeSlot(day, startTime, endTime, location));
        }
    }
    in.close();
}

static void removeCourseTimetable(const string& code) {
    ifstream in("data/timetables.txt");
    if (!in.is_open()) return;
    vector<string> lines;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        string c = line.substr(0, line.find(','));
        if (c != code) lines.push_back(line);
    }
    in.close();
    ofstream out("data/timetables.txt");
    for (auto& l : lines) out << l << "\n";
    out.close();
}

static void removeCourseEnrollments(const string& code) {
    ifstream in("data/enrollments.txt");
    if (!in.is_open()) return;
    vector<string> lines;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        string c = line.substr(0, line.find(','));
        if (c != code) lines.push_back(line);
    }
    in.close();
    ofstream out("data/enrollments.txt");
    for (auto& l : lines) out << l << "\n";
    out.close();
}

Administrator::Administrator(const string& username, const string& password)
    : User(username, password) {}

void Administrator::showDashboard() {
    cout << "===== Administrator Dashboard =====\n";
    cout << "1. Manage Users\n2. Manage Courses\n3. Generate Reports\n4. Logout\n";
}

void Administrator::manageUsers(LMS& lms) {
    int choice = 0;
    while (choice != 5) {
        cout << "\n--- Manage Users (data/users.txt) ---\n";
        cout << "1. List Users\n2. Add User\n3. Remove User\n4. Back\nChoice: ";
        cin >> choice;
        cin.ignore();
        switch (choice) {
        case 1: {
            auto users = lms.users.getAll();
            if (users.empty()) { cout << "No users found.\n"; break; }
            for (auto* u : users) {
                if (dynamic_cast<Student*>(u)) cout << *static_cast<Student*>(u);
                else if (dynamic_cast<Lecturer*>(u)) cout << *static_cast<Lecturer*>(u);
                else cout << *static_cast<Administrator*>(u);
                cout << "\n";
            }
            break;
        }
        case 2: {
            string name, username, password;
            int year = 0;
            cout << "User type (1. Student, 2. Lecturer): ";
            int type;
            cin >> type;
            cin.ignore();
            cout << "Name: ";
            getline(cin, name);
            cout << "Username: ";
            getline(cin, username);
            cout << "Password: ";
            getline(cin, password);
            if (username.empty() || password.empty() || name.empty()) {
                cout << "All fields are required.\n";
                break;
            }
            if (lms.authEngine.findUser(username)) {
                cout << "Username already exists.\n";
                break;
            }
            User* user = nullptr;
            if (type == 1) {
                cout << "Year (1-4): ";
                cin >> year;
                cin.ignore();
                user = new Student(name, username, password, year);
            } else {
                user = new Lecturer(name, username, password);
            }
            lms.users.save(user);
            lms.authEngine.registerUser(user);
            cout << "User added to data/users.txt.\n";
            break;
        }
        case 3: {
            string username;
            cout << "Enter username to remove: ";
            getline(cin, username);
            if (lms.users.find(username)) {
                lms.users.remove(username);
                cout << "User removed from data/users.txt.\n";
            } else {
                cout << "User not found.\n";
            }
            break;
        }
        case 4:
            choice = 5;
            break;
        default:
            cout << "Invalid choice.\n";
        }
    }
}

void Administrator::manageCourses(LMS& lms) {
    int choice = 0;
    while (choice != 6) {
        cout << "\n--- Manage Courses (data/courses.txt) ---\n";
        cout << "1. List Courses\n2. Add Course\n3. Remove Course\n4. Enter Timetable (data/timetables.txt)\n5. Back\nChoice: ";
        cin >> choice;
        cin.ignore();
        switch (choice) {
        case 1: {
            auto courses = lms.courses.getAll();
            if (courses.empty()) { cout << "No courses found.\n"; break; }
            for (auto* c : courses) cout << *c << "\n";
            break;
        }
        case 2: {
            string code, title, type, lecturerId;
            int credits, capacity;
            cout << "Course type (1. Lecture, 2. Lab, 3. Project): ";
            int ctype;
            cin >> ctype;
            cin.ignore();
            cout << "Code: ";
            getline(cin, code);
            cout << "Title: ";
            getline(cin, title);
            cout << "Credits: ";
            cin >> credits;
            cout << "Capacity: ";
            cin >> capacity;
            cin.ignore();
            cout << "Lecturer ID (or leave empty): ";
            getline(cin, lecturerId);
            Course* course = nullptr;
            if (ctype == 1) course = new LectureCourse(code, title, credits, capacity);
            else if (ctype == 2) course = new LabCourse(code, title, credits, capacity);
            else course = new ProjectCourse(code, title, credits, capacity);
            if (!lecturerId.empty()) course->setAssignedLecturer(lecturerId);
            lms.courses.save(course);
            cout << "Course added to data/courses.txt.\n";
            break;
        }
        case 3: {
            string code;
            cout << "Enter course code to remove: ";
            getline(cin, code);
            if (lms.courses.find(code)) {
                lms.courses.remove(code);
                removeCourseTimetable(code);
                removeCourseEnrollments(code);
                cout << "Course removed from data/courses.txt, timetable from data/timetables.txt, and enrollments from data/enrollments.txt.\n";
            } else {
                cout << "Course not found.\n";
            }
            break;
        }
        case 4: {
            int tChoice = 0;
            while (tChoice != 5) {
                cout << "\n--- Enter Timetable ---\n";
                auto courses = lms.courses.getAll();
                if (courses.empty()) {
                    cout << "No courses available.\n";
                    tChoice = 5;
                    break;
                }
                cout << "Select course:\n";
                for (size_t i = 0; i < courses.size(); i++) {
                    cout << "  " << (i + 1) << ". " << courses[i]->getCode()
                         << " - " << courses[i]->getTitle() << "\n";
                }
                cout << courses.size() + 1 << ". Back\nChoice: ";
                cin >> tChoice;
                cin.ignore();
                if (tChoice < 1 || tChoice > (int)courses.size()) { tChoice = 5; break; }
                Course* course = courses[tChoice - 1];
                course->getTimetable()->clear();
                loadCourseTimetable(course);
                cout << "Timetable loaded from data/timetables.txt ("
                     << course->getTimetable()->getSlots().size() << " slots).\n";
                int slotChoice = 0;
                while (slotChoice != 5) {
                    cout << "\n--- Timetable: " << course->getCode() << " ---\n";
                    cout << "1. Add Slot\n2. Remove Slot\n3. View Timetable\n4. Back\nChoice: ";
                    cin >> slotChoice;
                    cin.ignore();
                    switch (slotChoice) {
                    case 1: {
                        string day, startTime, endTime, location;
                        cout << "Day (e.g. Mon, Tue): ";
                        getline(cin, day);
                        cout << "Start time (e.g. 09:00): ";
                        getline(cin, startTime);
                        cout << "End time (e.g. 11:00): ";
                        getline(cin, endTime);
                        cout << "Location (e.g. Room A): ";
                        getline(cin, location);
                        TimeSlot newSlot(day, startTime, endTime, location);
                        if (course->getTimetable()->hasClash(newSlot)) {
                            cout << "Time clash detected! Slot not added.\n";
                            break;
                        }
                        course->getTimetable()->addSlot(newSlot);
                        saveCourseTimetable(course);
                        cout << "Slot added to data/timetables.txt.\n";
                        break;
                    }
                    case 2: {
                        string day, startTime, endTime, location;
                        cout << "Day: ";
                        getline(cin, day);
                        cout << "Start time: ";
                        getline(cin, startTime);
                        cout << "End time: ";
                        getline(cin, endTime);
                        cout << "Location: ";
                        getline(cin, location);
                        TimeSlot remSlot(day, startTime, endTime, location);
                        course->getTimetable()->removeSlot(remSlot);
                        saveCourseTimetable(course);
                        cout << "Slot removed in data/timetables.txt.\n";
                        break;
                    }
                    case 3:
                        course->getTimetable()->display();
                        break;
                    case 4:
                        slotChoice = 5;
                        break;
                    default:
                        cout << "Invalid choice.\n";
                    }
                }
            }
            break;
        }
        case 5:
            choice = 6;
            break;
        default:
            cout << "Invalid choice.\n";
        }
    }
}

void Administrator::generateReports(LMS& lms) {
    int choice = 0;
    while (choice != 8) {
        cout << "\n--- Generate Reports ---\n";
        cout << "1. Student Attendance\n2. Lecturer Course\n3. Lecturer Workload\n";
        cout << "4. Lecture Schedule\n5. Eligibility\n6. Defaulters\n7. Capacity Utilization\n8. Back\nChoice: ";
        cin >> choice;
        cin.ignore();
        try {
            unique_ptr<Report> report;
            switch (choice) {
            case 1: {
                string studentId;
                cout << "Enter student index (e.g., STU-1): ";
                getline(cin, studentId);
                report = make_unique<StudentAttendanceReport>(studentId);
                break;
            }
            case 2: report = make_unique<LecturerCourseReport>(); break;
            case 3: report = make_unique<LecturerWorkloadReport>(); break;
            case 4: report = make_unique<LectureScheduleReport>(); break;
            case 5: report = make_unique<EligibilityReport>(); break;
            case 6: report = make_unique<DefaultersReport>(); break;
            case 7: report = make_unique<CapacityUtilizationReport>(); break;
            case 8: break;
            default: cout << "Invalid.\n"; continue;
            }
            if (choice != 8) {
                report->generate(lms);
                cout << "Report: " << report->title() << "\n";
                report->exportCSV("data/" + report->title() + ".csv");
                cout << "Exported to data/" << report->title() << ".csv\n";
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }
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
