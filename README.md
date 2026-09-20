# Learning Management System (LMS) - CO2203 OOP Module

A C++ object-oriented learning management system supporting student enrolment,
lecturer attendance sessions, administrator reporting, and CSV-backed persistence.

## Project Structure

```
LMS-console/
├── include/lms/          # Header files (public API)
├── src/                  # Implementation files (.cpp)
├── data/                 # Runtime data files (users, courses, reports)
├── tests/                # Test files
├── build/                # Build output (lms.exe, .o files)
├── CMakeLists.txt        # Build configuration
├── LMS-System.puml       # System design (UML diagrams)
└── README.md
```

## Build

### CMake (recommended)

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### g++ directly

```bash
g++ -std=c++17 -Wall -Wextra -I include/lms src/*.cpp -o lms.exe
```

### Build and run tests

```bash
mkdir build && cd build
cmake .. -DBUILD_TESTING=ON
cmake --build .
ctest
```

## Run

From the project root:

```bash
.\build\lms.exe
```

> The program reads from the `data/` directory relative to the working directory,
> so always run from the project root.

## Seed Data

- **Users** (`data/users.txt`): 20 students, 5 lecturers, 1 administrator
- **Courses** (`data/courses.txt`): 5 courses (3 lecture, 1 lab, 1 project)

### Login Credentials

Admin credentials are hardcoded in `main.cpp` and also seeded in `data/users.txt`.

| Role | Username | Password |
|------|----------|----------|
| Admin | aeonix | pass123 |
| Lecturer | frank | lect_f1 |
| Lecturer | grace | lect_f2 |
| Lecturer | henry | lect_f3 |
| Lecturer | irene | lect_f4 |
| Lecturer | jack | lect_f5 |
| Student | david | pass_s01 |
| Student | emma | pass_s02 |
| Student | frankg | pass_s03 |
| Student | gracek | pass_s04 |
| Student | henryt | pass_s05 |
| Student | irenek | pass_s06 |
| Student | jacka | pass_s07 |
| Student | karen | pass_s08 |
| Student | leo | pass_s09 |
| Student | maria | pass_s10 |
| Student | nathan | pass_s11 |
| Student | olivia | pass_s12 |
| Student | peter | pass_s13 |
| Student | quinn | pass_s14 |
| Student | rachel | pass_s15 |
| Student | sam | pass_s16 |
| Student | tina | pass_s17 |
| Student | uma | pass_s18 |
| Student | victor | pass_s19 |
| Student | wendy | pass_s20 |

## Usage Walkthrough

### Main Menu

```
1. Login as Admin
2. Login as Student
3. Login as Lecturer
4. Exit
```

Students and Lecturers must register first (name, username, password, year for
students) before accessing their role-specific menu.

### Per-Role Features

**Student**: Enrol/drop courses (with capacity, prerequisite, and timetable-clash
checks), view timetable and dashboard.

**Lecturer**: View enrolment lists, open attendance sessions (QR token capture
mechanism), view courses, view dashboard.

**Administrator**: Manage users/courses, view all users, view dashboard, generate
and export reports (CSV): Student Attendance, Lecturer Course, Lecturer Workload,
Lecture Schedule, Eligibility, Defaulters, Capacity Utilization.

### Reports (Admin)

All reports are generated and exported to `data/<Report Title>.csv`:

| # | Report | Description |
|---|--------|-------------|
| 1 | Student Attendance | Per-student attendance summary |
| 2 | Lecturer Course | Courses taught by each lecturer |
| 3 | Lecturer Workload | Credit-based workload per lecturer |
| 4 | Lecture Schedule | All timetable slots |
| 5 | Eligibility | Students meeting prerequisites |
| 6 | Defaulters | Students below attendance threshold |
| 7 | Capacity Utilization | Enrolment vs. capacity per course |

## Tests

The project includes a comprehensive test suite (`tests/test_suite.cpp`) that validates the
exception hierarchy, course creation/grading, timetable clash detection,
prerequisite handling, student creation, repository persistence, attendance
corrections, and all report generation features.

Run the tests:

```bash
cd build
ctest
```

## Architecture Notes

- **Polymorphic dispatch** via `User::showDashboard()` virtual method
- **Domain exceptions** (`DomainException` hierarchy) thrown in domain layer,
  caught at UI boundary (`main.cpp`)
- **Dependency Inversion**: `AttendanceSession` depends on `AttendanceCapture`
  base — swap QR/FileReplay with a one-line constructor change
- **Composition chain**: Course -> Timetable -> TimeSlot;
  Course -> AttendanceRegister -> AttendanceSession -> AttendanceRecord
  -> CorrectionEntry
- **Repository\<T\>** provides generic file-backed persistence with factory
  pattern for polymorphic loading of Users (Student/Lecturer/Administrator)
  and Courses (LectureCourse/LabCourse/ProjectCourse)

See [LMS-System.puml](LMS-System.puml) for the UML class diagram and system design
documentation.

## Data Files

### users.txt

```
TYPE,username,password,name,extra...
```

- `LECT`  -> Lecturer  (name, lecturerId)
- `STU`   -> Student   (name, studentId, year)
- `ADMIN` -> Administrator (username, password)

### courses.txt

```
COURSE,subtype,code,title,credits,capacity,lecturerId
```

- subtype: `LECT`, `LAB`, `PROJ`