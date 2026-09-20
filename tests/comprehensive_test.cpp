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
#include "correction_entry.hpp"
#include "attendance_register.hpp"
#include "student_attendance_report.hpp"
#include "lecturer_course_report.hpp"
#include "lecturer_workload_report.hpp"
#include "lecture_schedule_report.hpp"
#include "eligibility_report.hpp"
#include "defaulters_report.hpp"
#include "capacity_utilization_report.hpp"

#include <iostream>
#include <cassert>
#include <fstream>
#include <sstream>

using namespace std;

static int testsPassed = 0;
static int testsTotal = 0;

#define TEST_ASSERT(cond, name) do { \
    testsTotal++; \
    if (cond) { \
        testsPassed++; \
        cout << "[PASS] " << name << "\n"; \
    } else { \
        cerr << "[FAIL] " << name << " at line " << __LINE__ << "\n"; \
        assert(false); \
    } \
} while(0)

void testExceptions() {
    cout << "\n--- Testing Exception Hierarchy ---\n";
    try {
        throw DomainException("base exception");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "base exception", "DomainException");
    }

    try {
        throw NotEnrolledException("Not enrolled");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Not enrolled", "NotEnrolledException as DomainException");
    }

    try {
        throw SessionClosedException("Session closed");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Session closed", "SessionClosedException");
    }

    try {
        throw DuplicateAttendanceException("Duplicate attendance");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Duplicate attendance", "DuplicateAttendanceException");
    }

    try {
        throw CourseFullException("Full course");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Full course", "CourseFullException");
    }

    try {
        throw PrerequisiteNotMetException("Prereq missing");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Prereq missing", "PrerequisiteNotMetException");
    }

    try {
        throw TimetableClashException("Clash detected");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Clash detected", "TimetableClashException");
    }

    try {
        throw CorruptDataException("Corrupt data");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Corrupt data", "CorruptDataException");
    }

    try {
        throw MissingDataException("Missing data");
    } catch (const DomainException& e) {
        TEST_ASSERT(string(e.what()) == "Missing data", "MissingDataException");
    }
}

void testUsersAndAuth() {
    cout << "\n--- Testing Users & Authentication ---\n";
    Administrator admin("admin", "admin123");
    TEST_ASSERT(admin.getUsername() == "admin", "Admin username");
    TEST_ASSERT(admin.checkPassword("admin123"), "Admin valid password");
    TEST_ASSERT(!admin.checkPassword("wrong"), "Admin invalid password");
    TEST_ASSERT(admin.toCSV() == "ADMIN,admin,admin123", "Admin toCSV");

    Administrator* adminFromCsv = Administrator::fromCSV("ADMIN,admin,admin123");
    TEST_ASSERT(adminFromCsv != nullptr && adminFromCsv->getUsername() == "admin", "Admin fromCSV");
    delete adminFromCsv;

    Lecturer lect("Dr. Smith", "prof_smith", "smith123");
    TEST_ASSERT(lect.getName() == "Dr. Smith", "Lecturer name");
    TEST_ASSERT(lect.getUsername() == "prof_smith", "Lecturer username");
    TEST_ASSERT(lect.checkPassword("smith123"), "Lecturer password");
    string lectCsv = lect.toCSV();
    TEST_ASSERT(lectCsv.find("LECT,prof_smith,smith123,Dr. Smith") == 0, "Lecturer toCSV format");

    Lecturer* lectFromCsv = Lecturer::fromCSV("LECT,prof_smith,smith123,Dr. Smith,LECT-1");
    TEST_ASSERT(lectFromCsv != nullptr && lectFromCsv->getLecturerId() == "LECT-1", "Lecturer fromCSV");
    delete lectFromCsv;

    Student stu("Alice Johnson", "alice", "alice123", 1);
    TEST_ASSERT(stu.getName() == "Alice Johnson", "Student name");
    TEST_ASSERT(stu.getUsername() == "alice", "Student username");
    TEST_ASSERT(stu.getYear() == 1, "Student year");
    TEST_ASSERT(stu.checkPassword("alice123"), "Student password");
    string stuCsv = stu.toCSV();
    TEST_ASSERT(stuCsv.find("STU,alice,alice123,Alice Johnson") == 0, "Student toCSV format");

    Student* stuFromCsv = Student::fromCSV("STU,alice,alice123,Alice Johnson,STU-1,1");
    TEST_ASSERT(stuFromCsv != nullptr && stuFromCsv->getIndex() == "STU-1" && stuFromCsv->getYear() == 1, "Student fromCSV");
    delete stuFromCsv;

    // Test Auth Engine
    UserAuthenticationEngine auth;
    auth.registerUser(&admin);
    auth.registerUser(&lect);
    auth.registerUser(&stu);

    TEST_ASSERT(auth.findUser("admin") == &admin, "Auth findUser admin");
    TEST_ASSERT(auth.findUser("prof_smith") == &lect, "Auth findUser lecturer");
    TEST_ASSERT(auth.findUser("alice") == &stu, "Auth findUser student");
    TEST_ASSERT(auth.findUser("nonexistent") == nullptr, "Auth findUser nonexistent");

    TEST_ASSERT(auth.authenticate("admin", "admin123") == &admin, "Auth authenticate success admin");
    TEST_ASSERT(auth.authenticate("prof_smith", "smith123") == &lect, "Auth authenticate success lecturer");
    TEST_ASSERT(auth.authenticate("alice", "alice123") == &stu, "Auth authenticate success student");
    TEST_ASSERT(auth.authenticate("alice", "wrong_pass") == nullptr, "Auth authenticate fail wrong pass");
    TEST_ASSERT(auth.authenticate("unknown", "pass") == nullptr, "Auth authenticate fail unknown user");
}

void testCoursesAndGrading() {
    cout << "\n--- Testing Courses & Polymorphic Grading ---\n";
    LectureCourse lc("CS101", "Introduction to Computer Science", 3, 40);
    lc.setAssignedLecturer("LECT-1");
    TEST_ASSERT(lc.getCode() == "CS101", "LectureCourse code");
    TEST_ASSERT(lc.getTitle() == "Introduction to Computer Science", "LectureCourse title");
    TEST_ASSERT(lc.getCredits() == 3, "LectureCourse credits");
    TEST_ASSERT(lc.getCapacity() == 40, "LectureCourse capacity");
    TEST_ASSERT(lc.getAssignedLecturer() == "LECT-1", "LectureCourse assigned lecturer");
    lc.calculateGrading(); // Virtual function execution
    TEST_ASSERT(lc.toCSV() == "COURSE,LECT,CS101,Introduction to Computer Science,3,40,LECT-1", "LectureCourse toCSV");

    Course* lcFromCsv = LectureCourse::fromCSV("COURSE,LECT,CS101,Introduction to Computer Science,3,40,LECT-1");
    TEST_ASSERT(lcFromCsv != nullptr && lcFromCsv->getCode() == "CS101", "LectureCourse fromCSV");
    delete lcFromCsv;

    LabCourse labc("CS101L", "Computer Science Lab", 1, 30);
    labc.setAssignedLecturer("LECT-2");
    labc.calculateGrading();
    TEST_ASSERT(labc.toCSV() == "COURSE,LAB,CS101L,Computer Science Lab,1,30,LECT-2", "LabCourse toCSV");

    Course* labFromCsv = LabCourse::fromCSV("COURSE,LAB,CS101L,Computer Science Lab,1,30,LECT-2");
    TEST_ASSERT(labFromCsv != nullptr && labFromCsv->getCode() == "CS101L", "LabCourse fromCSV");
    delete labFromCsv;

    ProjectCourse pc("CS401", "Software Engineering Capstone", 4, 20);
    pc.setAssignedLecturer("LECT-4");
    pc.calculateGrading();
    TEST_ASSERT(pc.toCSV() == "COURSE,PROJ,CS401,Software Engineering Capstone,4,20,LECT-4", "ProjectCourse toCSV");

    Course* pcFromCsv = ProjectCourse::fromCSV("COURSE,PROJ,CS401,Software Engineering Capstone,4,20,LECT-4");
    TEST_ASSERT(pcFromCsv != nullptr && pcFromCsv->getCode() == "CS401", "ProjectCourse fromCSV");
    delete pcFromCsv;

    // Prerequisite chaining
    LectureCourse advanced("CS201", "Data Structures", 4, 35);
    advanced.addPrerequisite(&lc);
    TEST_ASSERT(advanced.getPrerequisites().size() == 1, "Course prerequisite added");
    TEST_ASSERT(advanced.getPrerequisites()[0]->getCode() == "CS101", "Course prerequisite code match");
}

void testTimetableAndClashes() {
    cout << "\n--- Testing Timetable & TimeSlot Clash Logic ---\n";
    TimeSlot slotMonMorning("Mon", "09:00", "11:00", "Hall A101");
    TimeSlot slotMonOverlap("Mon", "10:00", "12:00", "Hall B201");
    TimeSlot slotMonAfternoon("Mon", "13:00", "15:00", "Hall A101");
    TimeSlot slotTueMorning("Tue", "09:00", "11:00", "Hall A101");

    TEST_ASSERT(slotMonMorning == slotMonOverlap, "TimeSlot overlap on same day (10:00 in 09:00-11:00)");
    TEST_ASSERT(!(slotMonMorning == slotMonAfternoon), "TimeSlot non-overlapping on same day");
    TEST_ASSERT(!(slotMonMorning == slotTueMorning), "TimeSlot non-overlapping on different days");

    Timetable tt;
    tt.addSlot(slotMonMorning);
    TEST_ASSERT(tt.getSlots().size() == 1, "Timetable slot count after add");
    TEST_ASSERT(tt.hasClash(slotMonOverlap), "Timetable detected clash with overlapping slot");
    TEST_ASSERT(!tt.hasClash(slotMonAfternoon), "Timetable no clash with non-overlapping slot");
    TEST_ASSERT(!tt.hasClash(slotTueMorning), "Timetable no clash with different day slot");

    tt.addSlot(slotTueMorning);
    TEST_ASSERT(tt.getSlots().size() == 2, "Timetable slot count 2");
    tt.removeSlot(slotTueMorning);
    TEST_ASSERT(tt.getSlots().size() == 1, "Timetable slot removed");
    tt.clear();
    TEST_ASSERT(tt.getSlots().empty(), "Timetable clear");
}

void testEnrollmentEngine() {
    cout << "\n--- Testing Enrollment Engine & Rule Enforcement ---\n";
    Student studentA("Alice", "alice_test", "pass", 1);
    LectureCourse prereqCourse("PREREQ101", "Basic Prereq", 3, 50);
    LectureCourse targetCourse("ADV201", "Advanced Course", 3, 50);
    targetCourse.addPrerequisite(&prereqCourse);

    // 1. Prerequisite check
    bool caughtPrereq = false;
    try {
        EnrollmentEngine::enrolStudent(studentA, targetCourse);
    } catch (const PrerequisiteNotMetException& e) {
        caughtPrereq = true;
    }
    TEST_ASSERT(caughtPrereq, "EnrollmentEngine blocked enrollment when prerequisite was not met");

    // Enrol in prerequisite first
    EnrollmentEngine::enrolStudent(studentA, prereqCourse);
    TEST_ASSERT(studentA.getEnrolledCourses().size() == 1, "Enrolled in prerequisite course");

    // Now enrol in advanced course
    EnrollmentEngine::enrolStudent(studentA, targetCourse);
    TEST_ASSERT(studentA.getEnrolledCourses().size() == 2, "Enrolled in advanced course after prereq met");

    // 2. Capacity Full Check
    Student studentB("Bob", "bob_test", "pass", 1);
    LectureCourse fullCourse("FULL101", "Full Course", 3, 0);
    bool caughtFull = false;
    try {
        EnrollmentEngine::enrolStudent(studentB, fullCourse);
    } catch (const CourseFullException& e) {
        caughtFull = true;
    }
    TEST_ASSERT(caughtFull, "EnrollmentEngine blocked enrollment when course capacity is full");

    // 3. Timetable Clash Check
    LectureCourse courseC1("C1", "Course 1", 3, 30);
    courseC1.getTimetable()->addSlot(TimeSlot("Mon", "09:00", "11:00", "Hall 1"));
    LectureCourse courseC2("C2", "Course 2", 3, 30);
    courseC2.getTimetable()->addSlot(TimeSlot("Mon", "10:00", "12:00", "Hall 2"));

    Student studentC("Charlie", "charlie_test", "pass", 1);
    EnrollmentEngine::enrolStudent(studentC, courseC1);
    TEST_ASSERT(studentC.getEnrolledCourses().size() == 1, "Student enrolled in Course 1");

    bool caughtClash = false;
    try {
        EnrollmentEngine::enrolStudent(studentC, courseC2);
    } catch (const TimetableClashException& e) {
        caughtClash = true;
    }
    TEST_ASSERT(caughtClash, "EnrollmentEngine blocked enrollment due to timetable clash");

    // 4. Drop course
    EnrollmentEngine::dropStudent(studentC, courseC1);
    TEST_ASSERT(studentC.getEnrolledCourses().empty(), "Student successfully dropped Course 1");
    TEST_ASSERT(!studentC.getTimetable()->hasClash(TimeSlot("Mon", "09:00", "11:00", "Hall 1")), "Timetable slot cleaned after drop");
}

void testAttendanceCaptureAndRegister() {
    cout << "\n--- Testing Attendance Capture, Sessions & Register ---\n";
    QRTokenCapture qr;
    qr.setSessionId("SESSION_CS101_001");
    qr.beginSession();
    string token1 = qr.generateToken();
    TEST_ASSERT(!token1.empty(), "QR Token generated");
    qr.captureNext();
    qr.endSession();

    AttendanceSession session("SESS-101", "CS101", &qr, 60);
    session.open();
    TEST_ASSERT(session.getIsOpen(), "AttendanceSession open");
    session.close();
    TEST_ASSERT(!session.getIsOpen(), "AttendanceSession closed");

    Student stu("Test Stu", "test_stu", "pass", 1);
    AttendanceRecord rec1("REC-1", &stu, "2026-09-20 09:00", "present", "LECT-1");
    TEST_ASSERT(rec1.getRecordId() == "REC-1", "AttendanceRecord id");
    TEST_ASSERT(rec1.getStatus() == "present", "AttendanceRecord status");
    string recCsv = rec1.toCSV();
    TEST_ASSERT(recCsv.find("ATT_RECORD,REC-1,") == 0, "AttendanceRecord toCSV");

    AttendanceRecord rec2("REC-2", &stu, "2026-09-21 09:00", "absent", "LECT-1");
    AttendanceRecord rec3("REC-3", &stu, "2026-09-22 09:00", "present", "LECT-1");

    AttendanceRegister reg;
    reg.addSession(session);
    reg.addRecord(rec1);
    reg.addRecord(rec2);
    reg.addRecord(rec3);

    CorrectionEntry corr("CORR-1", "REC-2");
    reg.addCorrection(corr);

    TEST_ASSERT(reg.getSessions().size() == 1, "Register sessions count");
    TEST_ASSERT(reg.getRecords().size() == 3, "Register records count");
    float pct = reg.calculatePercentage();
    TEST_ASSERT(pct > 66.0f && pct < 67.0f, "Register attendance percentage calculation (2/3 = 66.67%)");
}

void testLiveLmsAndAllReports() {
    cout << "\n--- Testing Full LMS System Integration & All 7 Reports ---\n";
    LMS lms;
    lms.loadData();

    // 1. Verify Users
    User* admin = lms.authEngine.findUser("admin");
    TEST_ASSERT(admin != nullptr && dynamic_cast<Administrator*>(admin) != nullptr, "Admin account loaded");

    User* lect1 = lms.authEngine.findUser("prof_smith");
    TEST_ASSERT(lect1 != nullptr && dynamic_cast<Lecturer*>(lect1) != nullptr, "Lecturer prof_smith loaded");

    User* stu1 = lms.authEngine.findUser("alice");
    TEST_ASSERT(stu1 != nullptr && dynamic_cast<Student*>(stu1) != nullptr, "Student alice loaded");

    // 2. Verify Courses
    Course* cs101 = lms.courses.find("CS101");
    TEST_ASSERT(cs101 != nullptr && cs101->getTitle() == "Introduction to Computer Science", "Course CS101 loaded");
    TEST_ASSERT(cs101->getAssignedLecturer() == "LECT-1", "CS101 assigned to LECT-1");

    Course* cs101l = lms.courses.find("CS101L");
    TEST_ASSERT(cs101l != nullptr && dynamic_cast<LabCourse*>(cs101l) != nullptr, "LabCourse CS101L loaded");

    Course* cs401 = lms.courses.find("CS401");
    TEST_ASSERT(cs401 != nullptr && dynamic_cast<ProjectCourse*>(cs401) != nullptr, "ProjectCourse CS401 loaded");

    // 3. Verify Timetables
    TEST_ASSERT(!cs101->getTimetable()->getSlots().empty(), "CS101 timetable slots loaded");
    TEST_ASSERT(cs101->getTimetable()->getSlots().size() == 2, "CS101 has 2 timetable slots");

    // 4. Verify Enrollments
    TEST_ASSERT(cs101->getCurrentEnrollment() > 0, "CS101 has enrollments");
    Student* alice = dynamic_cast<Student*>(stu1);
    TEST_ASSERT(alice != nullptr && alice->getEnrolledCourses().size() == 3, "Alice enrolled in 3 courses");

    // 5. Test All 7 Reports
    // Report 1: Student Attendance Report
    {
        StudentAttendanceReport sar("STU-1");
        sar.generate(lms);
        sar.exportCSV("data/test_student_attendance.csv");
        ifstream f("data/test_student_attendance.csv");
        TEST_ASSERT(f.is_open(), "StudentAttendanceReport exported to CSV");
        f.close();
    }

    // Report 2: Lecturer Course Report
    {
        LecturerCourseReport lcr;
        lcr.generate(lms);
        lcr.exportCSV("data/test_lecturer_course.csv");
        ifstream f("data/test_lecturer_course.csv");
        TEST_ASSERT(f.is_open(), "LecturerCourseReport exported to CSV");
        f.close();
    }

    // Report 3: Lecturer Workload Report
    {
        LecturerWorkloadReport lwr;
        lwr.generate(lms);
        lwr.exportCSV("data/test_lecturer_workload.csv");
        ifstream f("data/test_lecturer_workload.csv");
        TEST_ASSERT(f.is_open(), "LecturerWorkloadReport exported to CSV");
        f.close();
    }

    // Report 4: Lecture Schedule Report
    {
        LectureScheduleReport lsr;
        lsr.generate(lms);
        lsr.exportCSV("data/test_lecture_schedule.csv");
        ifstream f("data/test_lecture_schedule.csv");
        TEST_ASSERT(f.is_open(), "LectureScheduleReport exported to CSV");
        f.close();
    }

    // Report 5: Eligibility Report
    {
        EligibilityReport er;
        er.generate(lms);
        er.exportCSV("data/test_eligibility.csv");
        ifstream f("data/test_eligibility.csv");
        TEST_ASSERT(f.is_open(), "EligibilityReport exported to CSV");
        f.close();
    }

    // Report 6: Defaulters Report
    {
        DefaultersReport dr;
        dr.generate(lms);
        dr.exportCSV("data/test_defaulters.csv");
        ifstream f("data/test_defaulters.csv");
        TEST_ASSERT(f.is_open(), "DefaultersReport exported to CSV");
        f.close();
    }

    // Report 7: Capacity Utilization Report
    {
        CapacityUtilizationReport cur;
        cur.generate(lms);
        cur.exportCSV("data/test_capacity_utilization.csv");
        ifstream f("data/test_capacity_utilization.csv");
        TEST_ASSERT(f.is_open(), "CapacityUtilizationReport exported to CSV");
        f.close();
    }
}

int main() {
    cout << "==================================================\n";
    cout << "   COMPREHENSIVE LMS FUNCTION VERIFICATION SUITE   \n";
    cout << "==================================================\n";

    testExceptions();
    testUsersAndAuth();
    testCoursesAndGrading();
    testTimetableAndClashes();
    testEnrollmentEngine();
    testAttendanceCaptureAndRegister();
    testLiveLmsAndAllReports();

    cout << "\n==================================================\n";
    cout << "SUMMARY: " << testsPassed << "/" << testsTotal << " tests passed successfully!\n";
    cout << "==================================================\n";
    return (testsPassed == testsTotal) ? 0 : 1;
}
