# Learning Management System (LMS) - CO2203 OOP Module

## Build

```bash
cd lms
mkdir build && cd build
cmake ..
cmake --build .
```

Or with g++ directly:
```bash
g++ -std=c++17 -Wall -Wextra -I include \
    src/*.cpp -o ../lms-bin
```

## Run

```bash
./lms-bin
```

## Usage Walkthrough

### Seed Data

- **Users** (data/users.txt): 3 students, 2 lecturers, 1 administrator
- **Courses** (data/courses.txt): 4 courses (lecture, lab, project types)

### Login Credentials

| Role | Username | Password |
|------|----------|----------|
| Student | alice | pass123 |
| Student | bob | pass456 |
| Student | carol | pass789 |
| Lecturer | dave | lect123 |
| Lecturer | eve | lect456 |
| Admin | admin | admin123 |

### Per-Role Features

**Student**: Enrol/drop courses (with capacity, prerequisite, and timetable-clash checks), view timetable and dashboard.

**Lecturer**: View enrolment lists, open attendance sessions (QR token capture mechanism), view courses.

**Administrator**: Manage users/courses, generate and export reports (CSV): Student Attendance, Lecturer Course, Lecturer Workload, Lecture Schedule, Eligibility, Defaulters, Capacity Utilization.

### Architecture Notes

- Polymorphic dispatch via `User::showDashboard()` virtual method
- Domain exceptions (`DomainException` hierarchy) thrown in domain layer, caught at UI boundary
- Dependency Inversion: `AttendanceSession` depends on `AttendanceCapture` base — swap QR/FileReplay with a one-line constructor change
- Composition chain: Course → Timetable → TimeSlot; Course → AttendanceRegister → AttendanceSession → AttendanceRecord → CorrectionEntry
- Repository<T> provides generic file-backed persistence with factory pattern for polymorphic loading
