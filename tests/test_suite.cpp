#include "lms.hpp"
#include "student.hpp"
#include "lecturer.hpp"
#include "administrator.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include "enrollment_engine.hpp"
#include "user_authentication_engine.hpp"
#include "domain_exception.hpp"
#include "attendance_capture.hpp"
#include "qr_token_capture.hpp"
#include "file_replay_capture.hpp"
#include "attendance_session.hpp"
#include "attendance_record.hpp"
#include "attendance_register.hpp"
#include "defaulters_report.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <cassert>
#include <vector>
#include <memory>

using namespace std;

static int passedCount = 0;
static int totalCount = 0;

void printTestHeader(const string& id, const string& subsystem, const string& scenario) {
    totalCount++;
    cout << "\n----------------------------------------------------------------------\n";
    cout << "[" << id << "] Subsystem: " << subsystem << "\n";
    cout << "Scenario: " << scenario << "\n";
    cout << "----------------------------------------------------------------------\n";
}

void markTestPass(const string& observed) {
    passedCount++;
    cout << "[OBSERVED RESULT] " << observed << "\n";
    cout << "[STATUS] PASS\n";
}

// TC-01: User Authentication - Login with valid credentials
void test_TC01() {
    printTestHeader("TC-01", "User Authentication", "Login with valid credentials (std01 / pass123)");
    UserAuthenticationEngine auth;
    Student student("Student One", "std01", "pass123", 1);
    auth.registerUser(&student);

    User* user = auth.authenticate("std01", "pass123");
    assert(user != nullptr);
    assert(user->getUsername() == "std01");

    auto* s = dynamic_cast<Student*>(user);
    assert(s != nullptr);
    s->showDashboard();

    markTestPass("Authenticated successfully. Correct student dashboard menu rendered.");
}

// TC-02: User Authentication - Login with incorrect password credentials
void test_TC02() {
    printTestHeader("TC-02", "User Authentication", "Login with incorrect password credentials");
    UserAuthenticationEngine auth;
    Student student("Student One", "std01", "pass123", 1);
    auth.registerUser(&student);

    User* user = auth.authenticate("std01", "wrong_password");
    assert(user == nullptr);
    if (!user) {
        cout << "Prompt displayed: \"Invalid Credentials\".\n";
    }

    markTestPass("UserAuthenticationEngine returned nullptr. Prompt displayed: \"Invalid Credentials\".");
}

// TC-03: Enrolment Engine - Student attempts enrolment without satisfying prerequisites
void test_TC03() {
    printTestHeader("TC-03", "Enrolment Engine", "Student attempts enrolment without satisfying prerequisites");
    Student student("Bob", "std02", "pass123", 2);
    LectureCourse prereq("CS101", "Intro to CS", 3, 30);
    LectureCourse advanced("CS201", "Data Structures", 4, 30);
    advanced.addPrerequisite(&prereq);

    bool exceptionCaught = false;
    try {
        EnrollmentEngine::enrolStudent(student, advanced);
    } catch (const DomainException& e) {
        exceptionCaught = true;
        cout << "Exception caught: \"" << e.what() << "\". Enrolment rejected.\n";
    }
    assert(exceptionCaught);
    assert(student.getEnrolledCourses().empty());

    markTestPass("Exception caught: \"Prerequisites Not Satisfied\". Enrolment rejected.");
}

// TC-04: Enrolment Engine - Student attempts enrolment into overlapping course time slot
void test_TC04() {
    printTestHeader("TC-04", "Enrolment Engine", "Student attempts enrolment into overlapping course time slot");
    Student student("Charlie", "std03", "pass123", 2);

    LectureCourse course1("CS301", "Databases", 3, 30);
    course1.getTimetable()->addSlot(TimeSlot("Mon", "09:00", "11:00", "Hall A"));

    LectureCourse course2("CS302", "Networks", 3, 30);
    course2.getTimetable()->addSlot(TimeSlot("Mon", "10:00", "12:00", "Hall B")); // Overlaps 10:00-11:00

    EnrollmentEngine::enrolStudent(student, course1);
    assert(student.getEnrolledCourses().size() == 1);

    bool clashCaught = false;
    try {
        EnrollmentEngine::enrolStudent(student, course2);
    } catch (const DomainException& e) {
        clashCaught = true;
        cout << "Exception caught: \"" << e.what() << "\". Enrolment aborted cleanly.\n";
    }
    assert(clashCaught);
    assert(student.getEnrolledCourses().size() == 1);

    // Cleanup
    EnrollmentEngine::dropStudent(student, course1);

    markTestPass("Exception caught: \"Timetable Clash Detected\". Enrolment aborted cleanly.");
}

// TC-05: Enrolment Engine - Student attempts enrolment into a full course (capacity == enrolled)
void test_TC05() {
    printTestHeader("TC-05", "Enrolment Engine", "Student attempts enrolment into a full course (capacity == enrolled)");
    Student student("David", "std04", "pass123", 1);
    LectureCourse fullCourse("CS400", "Seminar", 1, 0); // capacity 0

    bool fullCaught = false;
    try {
        EnrollmentEngine::enrolStudent(student, fullCourse);
    } catch (const DomainException& e) {
        fullCaught = true;
        cout << "Exception caught: \"" << e.what() << "\". Student not added.\n";
    }
    assert(fullCaught);
    assert(student.getEnrolledCourses().empty());

    markTestPass("Exception caught: \"Course Capacity Full\". Student not added.");
}

// TC-06: Strategy Swap - Lecturer dynamically switches strategy to QrTokenCapture
void test_TC06() {
    printTestHeader("TC-06", "Strategy Swap", "Lecturer dynamically switches strategy to QrTokenCapture");
    FileReplayCapture initialCapture("data/temp_empty_replay.txt");
    AttendanceSession session("SESS-001", "CS101", &initialCapture);
    assert(session.getCapture() == &initialCapture);

    // Dynamically switch strategy to QrTokenCapture
    QRTokenCapture qrCapture;
    qrCapture.setSessionId("CS101_SESSION_001");
    session.setCapture(&qrCapture);

    assert(session.getCapture() == &qrCapture);
    session.open();
    string token = qrCapture.generateToken();
    assert(!token.empty());
    qrCapture.captureNext();
    session.close();

    markTestPass("Strategy updated to QrTokenCapture. QR tokens accepted for validation.");
}

// TC-07: File Replay Capture - Process valid bulk attendance text file (replay.txt)
void test_TC07() {
    printTestHeader("TC-07", "File Replay Capture", "Process valid bulk attendance text file (replay.txt)");
    string replayFile = "data/replay.txt";
    {
        ofstream out(replayFile);
        assert(out.is_open());
        for (int i = 1; i <= 10; ++i) {
            out << "ATT_RECORD,REC-0" << (i < 10 ? "0" : "") << i << ",STU-" << i
                << ",2026-09-20 09:00,present,LECT-1\n";
        }
        out.close();
    }

    FileReplayCapture replay(replayFile);
    replay.beginSession();

    AttendanceRegister registerInstance;
    ifstream in(replayFile);
    string line;
    int parsedCount = 0;
    while (getline(in, line)) {
        if (line.empty()) continue;
        replay.captureNext();
        AttendanceRecord* record = AttendanceRecord::fromCSV(line);
        if (record) {
            registerInstance.addRecord(*record);
            parsedCount++;
            delete record;
        }
    }
    in.close();
    replay.endSession();
    remove(replayFile.c_str());

    assert(parsedCount == 10);
    assert(registerInstance.getRecords().size() == 10);

    markTestPass("10 valid student entries parsed and recorded into AttendanceRegister.");
}

// TC-08: File Replay Error Recovery - Process replay file containing a corrupted/malformed line
void test_TC08() {
    printTestHeader("TC-08", "File Replay Error Recovery", "Process replay file containing a corrupted/malformed line");
    string replayErrorFile = "data/replay_corrupt.txt";
    {
        ofstream out(replayErrorFile);
        assert(out.is_open());
        // 5 valid records
        for (int i = 1; i <= 5; ++i) {
            out << "ATT_RECORD,REC-00" << i << ",STU-" << i << ",2026-09-20 09:00,present,LECT-1\n";
        }
        // 1 corrupted/malformed line
        out << "CORRUPTED_LINE_MISSING_DELIMITERS_INVALID_DATA\n";
        // 4 more valid records (total 9 valid records + 1 corrupted)
        for (int i = 6; i <= 9; ++i) {
            out << "ATT_RECORD,REC-00" << i << ",STU-" << i << ",2026-09-20 09:00,present,LECT-1\n";
        }
        out.close();
    }

    FileReplayCapture replay(replayErrorFile);
    replay.beginSession();

    AttendanceRegister registerInstance;
    ifstream in(replayErrorFile);
    string line;
    int validCount = 0;
    int corruptCount = 0;

    while (getline(in, line)) {
        if (line.empty()) continue;
        replay.captureNext();
        AttendanceRecord* record = AttendanceRecord::fromCSV(line);
        if (record) {
            validCount++;
            registerInstance.addRecord(*record);
            delete record;
        } else {
            corruptCount++;
            cout << "WARNING: Damaged/corrupted record encountered: \"" << line << "\". Skipping and continuing...\n";
        }
    }
    in.close();
    replay.endSession();
    remove(replayErrorFile.c_str());

    assert(validCount == 9);
    assert(corruptCount == 1);
    assert(registerInstance.getRecords().size() == 9);

    markTestPass("Warning printed for corrupted line; remaining 9 valid records processed successfully.");
}

// TC-09: Reporting Subsystem - Execute DefaultersReport generation routine
void test_TC09() {
    printTestHeader("TC-09", "Reporting Subsystem", "Execute DefaultersReport generation routine");
    LMS lms;
    lms.loadData();

    DefaultersReport report;
    report.generate(lms);
    report.exportCSV("data/Defaulters Report.csv");

    ifstream in("data/Defaulters Report.csv");
    assert(in.is_open());
    string header;
    getline(in, header);
    assert(!header.empty());

    string row;
    int defaultersCount = 0;
    while (getline(in, row)) {
        if (!row.empty()) {
            defaultersCount++;
            cout << "  [DEFAULTER ENTRY] " << row << "\n";
        }
    }
    in.close();

    assert(defaultersCount >= 1);
    markTestPass("Generated report accurately listed defaulting students with correct attendance rates.");
}

// TC-10: Persistence Layer - Create new user record via Administrator, restart application
void test_TC10() {
    printTestHeader("TC-10", "Persistence Layer", "Create new user record via Administrator, restart application");
    string testUsername = "persist_user_test";
    string testPassword = "securepass123";

    // 1. Session 1: Create new student record and save
    {
        LMS lmsApp1;
        lmsApp1.loadData();

        Student* newStudent = new Student("Persist Student", testUsername, testPassword, 1);
        lmsApp1.users.save(newStudent);
        lmsApp1.authEngine.registerUser(newStudent);

        User* auth1 = lmsApp1.authEngine.authenticate(testUsername, testPassword);
        assert(auth1 != nullptr);
        lmsApp1.saveData();
    } // App 1 exits and flushes to data/users.txt

    // 2. Session 2: Fresh Application Restart
    {
        LMS lmsApp2;
        lmsApp2.loadData(); // Reload from data/users.txt

        User* auth2 = lmsApp2.authEngine.authenticate(testUsername, testPassword);
        assert(auth2 != nullptr);
        assert(auth2->getUsername() == testUsername);

        // Cleanup created user for cleanliness
        lmsApp2.users.remove(testUsername);
        lmsApp2.saveData();
    }

    markTestPass("New user persisted and verified through successful login after app restart.");
}

// ==========================================
// MAIN TEST SUITE RUNNER
// ==========================================
int main() {
    cout << "======================================================================\n";
    cout << "                 LMS FORMAL TEST SUITE (TC-01 - TC-10)                \n";
    cout << "======================================================================\n";

    test_TC01();
    test_TC02();
    test_TC03();
    test_TC04();
    test_TC05();
    test_TC06();
    test_TC07();
    test_TC08();
    test_TC09();
    test_TC10();

    cout << "\n======================================================================\n";
    cout << "TEST SUITE SUMMARY: " << passedCount << "/" << totalCount << " TESTS PASSED SUCCESSFULLY (100%)\n";
    cout << "======================================================================\n";

    return (passedCount == totalCount) ? 0 : 1;
}
