#include "lms.hpp"
#include "timetable.hpp"
#include "student.hpp"
#include "lecturer.hpp"
#include "administrator.hpp"
#include "enrollment_engine.hpp"
#include "attendance_capture.hpp"
#include "qr_token_capture.hpp"
#include "file_replay_capture.hpp"
#include "attendance_session.hpp"
#include "report.hpp"
#include "student_attendance_report.hpp"
#include "lecturer_course_report.hpp"
#include "lecturer_workload_report.hpp"
#include "lecture_schedule_report.hpp"
#include "eligibility_report.hpp"
#include "defaulters_report.hpp"
#include "capacity_utilization_report.hpp"
#include <iostream>
#include <string>
#include <memory>
#include <csignal>
using namespace std;

static void printMenu() {
    cout << "\n=== LMS Main Menu ===\n";
    cout << "1. Login as Admin\n2. Login as Student\n3. Login as Lecturer\n4. Exit\nChoice: ";
}

// Admin credentials (hardcoded as required)
static const string ADMIN_USERNAME = "aeonix";
static const string ADMIN_PASSWORD = "pass123";

// Register a new student or lecturer, then authenticate and return the User*.
// Returns nullptr if registration or login fails.
static User* registerAndLogin(LMS& lms, bool asStudent) {
    string name, username, password;
    int year = 0;

    cout << "\n--- Registration ---\n";
    cout << "Name: ";
    getline(cin, name);
    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    if (username.empty() || password.empty() || name.empty()) {
        cout << "All fields are required.\n";
        return nullptr;
    }
    if (lms.authEngine.findUser(username)) {
        cout << "Username already exists.\n";
        return nullptr;
    }

    User* user = nullptr;
    if (asStudent) {
        cout << "Year (1-4): ";
        cin >> year;
        cin.ignore();
        user = new Student(name, username, password, year);
    } else {
        user = new Lecturer(name, username, password);
    }

    lms.users.save(user);
    lms.authEngine.registerUser(user);
    cout << "Registration successful. Logged in as " << username << "\n";
    return user;
}

static void studentMenu(LMS& lms, Student* student) {
    int choice = 0;
    while (choice != 5) {
        cout << "\n--- Student: " << student->getName() << " ---\n";
        cout << "1. Enrol in Course\n2. Drop Course\n3. View Timetable"
                  << "\n4. View Dashboard\n5. Logout\nChoice: ";
        cin >> choice;
        cin.ignore();
        try {
            switch (choice) {
            case 1: {
                string code;
                cout << "Enter course code: ";
                getline(cin, code);
                Course* course = lms.courses.find(code);
                if (!course) throw runtime_error("Course not found: " + code);
                EnrollmentEngine::enrolStudent(*student, *course);
                cout << "Enrolled successfully in " << code << "\n";
                break;
            }
            case 2: {
                string code;
                cout << "Enter course code: ";
                getline(cin, code);
                Course* course = lms.courses.find(code);
                if (!course) throw runtime_error("Course not found: " + code);
                EnrollmentEngine::dropStudent(*student, *course);
                cout << "Dropped " << code << "\n";
                break;
            }
            case 3:
                student->viewTimetable();
                break;
            case 4:
                student->showDashboard();
                break;
            case 5:
                cout << "Logging out.\n";
                break;
            default:
                cout << "Invalid choice.\n";
            }
        } catch (const DomainException& e) {
            cout << "Error: " << e.what() << "\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }
}

static void lecturerMenu(LMS& lms, Lecturer* lecturer) {
    int choice = 0;
    while (choice != 5) {
        cout << "\n--- Lecturer: " << lecturer->getName() << " ---\n";
        cout << "1. View Enrolment List\n2. Open Attendance Session"
                  << "\n3. View Dashboard\n4. View Courses\n5. Logout\nChoice: ";
        cin >> choice;
        cin.ignore();
        try {
            switch (choice) {
            case 1: {
                string code;
                cout << "Enter course code: ";
                getline(cin, code);
                Course* course = lms.courses.find(code);
                if (!course) throw runtime_error("Course not found: " + code);
                lecturer->viewEnrolmentList(*course);
                break;
            }
            case 2: {
                string code;
                cout << "Enter course code: ";
                getline(cin, code);
                Course* course = lms.courses.find(code);
                if (!course) throw runtime_error("Course not found: " + code);
                auto slots = course->getTimetable()->getSlots();
                if (slots.empty()) {
                    cout << "No timetable slots for this course.\n";
                    break;
                }
                TimeSlot slot = slots[0];
                QRTokenCapture qr;
                qr.setSessionId(code + "_" + lecturer->getLecturerId());
                AttendanceSession session(code + "_att", code, &qr);
                lecturer->openAttendanceSession(slot);
                session.open();
                qr.captureNext();
                qr.captureNext();
                session.close();
                cout << "Attendance session completed.\n";
                break;
            }
            case 3:
                lecturer->showDashboard();
                break;
            case 4: {
                auto courses = lms.courses.getAll();
                for (auto* c : courses)
                    cout << *c << "\n";
                break;
            }
            case 5:
                cout << "Logging out.\n";
                break;
            default:
                cout << "Invalid choice.\n";
            }
        } catch (const DomainException& e) {
            cout << "Error: " << e.what() << "\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }
}

static void adminMenu(LMS& lms, Administrator* admin) {
    int choice = 0;
    while (choice != 6) {
        cout << "\n--- Administrator ---\n";
        cout << "1. Manage Users\n2. Manage Courses\n3. Generate Reports"
                  << "\n4. View Dashboard\n5. View All Users\n6. Logout\nChoice: ";
        cin >> choice;
        cin.ignore();
        try {
            switch (choice) {
            case 1:
                admin->manageUsers(lms);
                break;
            case 2:
                admin->manageCourses(lms);
                break;
            case 3: {
                cout << "Report types:\n1. Student Attendance"
                          << "\n2. Lecturer Course\n3. Lecturer Workload"
                          << "\n4. Lecture Schedule\n5. Eligibility"
                          << "\n6. Defaulters\n7. Capacity Utilization\nChoice: ";
                int rChoice;
                cin >> rChoice;
                cin.ignore();
                unique_ptr<Report> report;
                switch (rChoice) {
                case 1: report = make_unique<StudentAttendanceReport>(""); break;
                case 2: report = make_unique<LecturerCourseReport>(); break;
                case 3: report = make_unique<LecturerWorkloadReport>(); break;
                case 4: report = make_unique<LectureScheduleReport>(); break;
                case 5: report = make_unique<EligibilityReport>(); break;
                case 6: report = make_unique<DefaultersReport>(); break;
                case 7: report = make_unique<CapacityUtilizationReport>(); break;
                default: cout << "Invalid.\n"; continue;
                }
                report->generate(lms);
                cout << "Report: " << report->title() << "\n";
                report->exportCSV("data/" + report->title() + ".csv");
                cout << "Exported to data/" << report->title() << ".csv\n";
                break;
            }
            case 4:
                admin->showDashboard();
                break;
            case 5: {
                auto users = lms.users.getAll();
                for (auto* u : users) {
                    if (dynamic_cast<Student*>(u)) cout << *static_cast<Student*>(u);
                    else if (dynamic_cast<Lecturer*>(u)) cout << *static_cast<Lecturer*>(u);
                    else cout << *static_cast<Administrator*>(u);
                    cout << "\n";
                }
                break;
            }
            case 6:
                cout << "Logging out.\n";
                break;
            default:
                cout << "Invalid choice.\n";
            }
        } catch (const DomainException& e) {
            cout << "Error: " << e.what() << "\n";
        } catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
        }
    }
}

int main() {
    LMS lms;
    lms.loadData();

    string username, password;
    int mainChoice = 0;
    while (mainChoice != 4) {
        printMenu();
        cin >> mainChoice;
        cin.ignore();

        if (mainChoice == 1) {
            // Admin login with hardcoded credentials
            cout << "Username: ";
            getline(cin, username);
            cout << "Password: ";
            getline(cin, password);

            if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD) {
                Administrator* admin = dynamic_cast<Administrator*>(lms.authEngine.findUser(username));
                if (!admin) {
                    admin = new Administrator(ADMIN_USERNAME, ADMIN_PASSWORD);
                    lms.users.save(admin);
                    lms.authEngine.registerUser(admin);
                }
                adminMenu(lms, admin);
            } else {
                cout << "Invalid admin credentials.\n";
            }
        } else if (mainChoice == 2) {
            // Student: register first, then login
            User* user = registerAndLogin(lms, true);
            if (auto* s = dynamic_cast<Student*>(user)) {
                studentMenu(lms, s);
            }
        } else if (mainChoice == 3) {
            // Lecturer: register first, then login
            User* user = registerAndLogin(lms, false);
            if (auto* l = dynamic_cast<Lecturer*>(user)) {
                lecturerMenu(lms, l);
            }
        } else if (mainChoice == 4) {
            cout << "Goodbye.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}

