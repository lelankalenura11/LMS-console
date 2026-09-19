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

static void printMainMenu() {
    cout << "\n=== LMS Main Menu ===\n";
    cout << "1. Admin Login\n2. New User\n3. Login\n4. Exit\nChoice: ";
}

static void printNewUserMenu() {
    cout << "\n=== New User ===\n";
    cout << "1. Register\n2. Back\nChoice: ";
}

static User* adminLogin(LMS& lms) {
    string username, password;

    cout << "\n--- Admin Login ---\n";
    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    if (username.empty() || password.empty()) {
        cout << "Username and password are required.\n";
        return nullptr;
    }

    User* user = lms.authEngine.authenticate(username, password);
    if (user && dynamic_cast<Administrator*>(user)) {
        cout << "Login successful. Welcome " << username << "\n";
        return user;
    } else {
        cout << "Invalid admin credentials.\n";
        return nullptr;
    }
}

static void newUserRegister(LMS& lms) {
    string name, username, password;
    int userType = 0;

    cout << "\n--- New User Registration ---\n";
    cout << "User type (1. Student, 2. Lecturer): ";
    cin >> userType;
    cin.ignore();

    if (userType != 1 && userType != 2) {
        cout << "Invalid user type.\n";
        return;
    }

    cout << "Name: ";
    getline(cin, name);
    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    if (username.empty() || password.empty() || name.empty()) {
        cout << "All fields are required.\n";
        return;
    }
    if (lms.authEngine.findUser(username)) {
        cout << "Username already exists.\n";
        return;
    }

    User* user = nullptr;
    if (userType == 1) {
        int year = 0;
        cout << "Year (1-4): ";
        cin >> year;
        cin.ignore();
        if (year < 1 || year > 4) {
            cout << "Invalid year. Must be 1-4.\n";
            return;
        }
        user = new Student(name, username, password, year);
    } else {
        user = new Lecturer(name, username, password);
    }

    lms.users.save(user);
    lms.authEngine.registerUser(user);
    cout << "Registration successful.\n";
}

static User* userLogin(LMS& lms) {
    string username, password;

    cout << "\n--- Login ---\n";
    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    if (username.empty() || password.empty()) {
        cout << "Username and password are required.\n";
        return nullptr;
    }

    User* user = lms.authEngine.authenticate(username, password);
    if (user) {
        cout << "Login successful. Welcome " << username << "\n";
        return user;
    } else {
        cout << "Invalid credentials.\n";
        return nullptr;
    }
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

                // Check if lecturer is assigned to this course
                if (course->getAssignedLecturer() != lecturer->getLecturerId()) {
                    cout << "You are not assigned to this course.\n";
                    break;
                }

                auto slots = course->getTimetable()->getSlots();
                if (slots.empty()) {
                    cout << "No timetable slots for this course.\n";
                    cout << "Please set up timetable via Admin -> Manage Courses -> Enter Timetable\n";
                    break;
                }

                cout << "\n--- Available Timetable Slots for " << code << " ---\n";
                for (size_t i = 0; i < slots.size(); i++) {
                    cout << i + 1 << ". " << slots[i].getDay() << " "
                         << slots[i].getStartTime() << "-" << slots[i].getEndTime()
                         << " @ " << slots[i].getLocation() << "\n";
                }
                cout << slots.size() + 1 << ". Back\nChoice: ";
                int slotChoice;
                cin >> slotChoice;
                cin.ignore();
                if (slotChoice < 1 || slotChoice > (int)slots.size()) {
                    break;
                }
                TimeSlot selectedSlot = slots[slotChoice - 1];

                QRTokenCapture qr;
                qr.setSessionId(code + "_" + lecturer->getLecturerId() + "_" + selectedSlot.getDay() + "_" + selectedSlot.getStartTime());
                AttendanceSession session(code + "_att", code, &qr);

                // Open attendance session
                session.open();
                lecturer->openAttendanceSession(selectedSlot);

                cout << "\n--- Attendance Session Active ---\n";
                cout << "Course: " << code << "\n";
                cout << "Slot: " << selectedSlot.getDay() << " " << selectedSlot.getStartTime() << "-" << selectedSlot.getEndTime() << " @ " << selectedSlot.getLocation() << "\n";
                cout << "QR Token: " << qr.generateToken() << "\n";
                cout << "\nEnrolled Students:\n";
                auto enrolledStudents = course->getEnrolledStudents();
                if (enrolledStudents.empty()) {
                    cout << "  No students enrolled.\n";
                } else {
                    for (const auto& studentIndex : enrolledStudents) {
                        for (auto* u : lms.users.getAll()) {
                            if (auto* s = dynamic_cast<Student*>(u)) {
                                if (s->getIndex() == studentIndex) {
                                    cout << "  - " << s->getIndex() << ": " << s->getName() << "\n";
                                    break;
                                }
                            }
                        }
                    }
                }
                cout << "\nOptions:\n1. Mark Student Present\n2. Mark Student Late\n3. Close Session\nChoice: ";

                int attChoice = 0;
                while (attChoice != 3) {
                    cin >> attChoice;
                    cin.ignore();
                    if (attChoice == 1 || attChoice == 2) {
                        string studentIndex;
                        cout << "Enter student index: ";
                        getline(cin, studentIndex);
                        
                        bool found = false;
                        for (const auto& enrolledIdx : enrolledStudents) {
                            if (enrolledIdx == studentIndex) {
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            cout << "Student not enrolled in this course.\n";
                            continue;
                        }
                        
                        string status = (attChoice == 1) ? "present" : "late";
                        string timestamp = "2026-09-19 " + selectedSlot.getStartTime();
                        
                        // Save to attendance.txt
                        ofstream out("data/attendance.txt", ios::app);
                        out << code << "," << studentIndex << "," << timestamp << "," << status << "," << lecturer->getLecturerId() << "\n";
                        out.close();
                        
                        qr.captureNext();
                        cout << "Attendance marked: " << studentIndex << " - " << status << "\n";
                    }
                }

                session.close();
                cout << "Attendance session completed.\n";
                break;
            }
            case 3:
                // Show lecturer dashboard with assigned courses and timetable
                {
                    cout << "\n=== Lecturer Dashboard ===\n";
                    cout << "Name: " << lecturer->getName() << " | ID: " << lecturer->getLecturerId() << "\n";
                    cout << "\n--- Your Assigned Courses ---\n";
                    auto courses = lms.courses.getAll();
                    bool hasCourses = false;
                    for (auto* c : courses) {
                        if (c->getAssignedLecturer() == lecturer->getLecturerId()) {
                            hasCourses = true;
                            cout << "\nCourse: " << c->getCode() << " - " << c->getTitle() << "\n";
                            auto slots = c->getTimetable()->getSlots();
                            if (slots.empty()) {
                                cout << "  No timetable slots configured.\n";
                            } else {
                                for (size_t i = 0; i < slots.size(); i++) {
                                    cout << "  " << i + 1 << ". " << slots[i].getDay() << " "
                                         << slots[i].getStartTime() << "-" << slots[i].getEndTime()
                                         << " @ " << slots[i].getLocation() << "\n";
                                }
                            }
                        }
                    }
                    if (!hasCourses) {
                        cout << "No courses assigned.\n";
                    }
                }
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

    int mainChoice = 0;
    while (mainChoice != 4) {
        printMainMenu();
        cin >> mainChoice;
        cin.ignore();

        if (mainChoice == 1) {
            // Admin Login only
            User* user = adminLogin(lms);
            if (auto* admin = dynamic_cast<Administrator*>(user)) {
                adminMenu(lms, admin);
            }
        } else if (mainChoice == 2) {
            // New User: Register only
            int newUserChoice = 0;
            while (newUserChoice != 2) {
                printNewUserMenu();
                cin >> newUserChoice;
                cin.ignore();

                if (newUserChoice == 1) {
                    newUserRegister(lms);
                } else if (newUserChoice == 2) {
                    break;
                } else {
                    cout << "Invalid choice.\n";
                }
            }
        } else if (mainChoice == 3) {
            // Login for existing users
            User* user = userLogin(lms);
            if (auto* s = dynamic_cast<Student*>(user)) {
                studentMenu(lms, s);
            } else if (auto* l = dynamic_cast<Lecturer*>(user)) {
                lecturerMenu(lms, l);
            } else if (auto* admin = dynamic_cast<Administrator*>(user)) {
                adminMenu(lms, admin);
            }
        } else if (mainChoice == 4) {
            cout << "Goodbye.\n";
        } else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}

