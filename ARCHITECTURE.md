# LMS Architecture

## Directory Layout

```
lms/
├── include/lms/          # Header files (public API)
├── src/                  # Implementation files (.cpp)
├── data/                 # Runtime data files
├── build/                # Build output (lms.exe, .o files)
├── tests/                # Test files
└── CMakeLists.txt        # Build configuration
```

## Core Classes

### User (base class)
- **Header:** `include/lms/user.hpp`
- **Impl:** `src/user.cpp`
- Base for `Student`, `Lecturer`, `Administrator`
- Manages `username`, `password`, CSV serialization
- Pure virtual `showDashboard()`

### Student
- **Header:** `include/lms/student.hpp`
- **Impl:** `src/student.cpp`
- Tracks enrolled courses, timetable, year
- `enrol()`, `drop()`, `viewTimetable()`, `showDashboard()`

### Lecturer
- **Header:** `include/lms/lecturer.hpp`
- **Impl:** `src/lecturer.cpp`
- Manages taught courses, attendance sessions
- `viewEnrolmentList()`, `openAttendanceSession()`

### Administrator
- **Header:** `include/lms/administrator.hpp`
- **Impl:** `src/administrator.cpp`
- System-level operations
- `manageUsers()`, `manageCourses()`, `generateReports()`

### Course (base class)
- **Header:** `include/lms/course.hpp`
- **Impl:** `src/course.cpp`
- Code, title, credits, capacity, timetable
- Subclasses: `LectureCourse`, `LabCourse`, `ProjectCourse`

### Repository<T> (generic template)
- **Header:** `include/lms/repository.hpp`
- Generic CRUD for file-backed collections
- `load()` reads CSV, `save()` writes CSV, `find()`, `getAll()`

### UserAuthenticationEngine
- **Header:** `include/lms/user_authentication_engine.hpp`
- **Impl:** `src/user_authentication_engine.cpp`
- In-memory `map<string, User*>`
- `registerUser()`, `authenticate()`, `findUser()`

### LMS (facade)
- **Header:** `include/lms/lms.hpp`
- **Impl:** `src/lms.cpp`
- Aggregates: `users`, `courses`, `authEngine`
- `loadData()` / `saveData()`

## Data Flow

```
main.cpp
  └─ LMS::loadData()
       ├─ Repository<User>::load()      → reads data/users.txt
       │    └─ Factory dispatch:
       │         ├─ "STU"  → Student::fromCSV()
       │         ├─ "LECT" → Lecturer::fromCSV()
       │         └─ "ADMIN"→ Administrator::fromCSV()
       └─ Repository<Course>::load()    → reads data/courses.txt
            └─ Factory dispatch:
                 ├─ "LECT" → LectureCourse::fromCSV()
                 ├─ "LAB"  → LabCourse::fromCSV()
                 └─ "PROJ" → ProjectCourse::fromCSV()
```

## CSV Format

### users.txt
```
TYPE,username,password,name,extra...
```
- `STU` → `Student` (name, index, year)
- `LECT` → `Lecturer` (name, lecturerId)
- `ADMIN` → `Administrator`

### courses.txt
```
COURSE,subtype,code,title,credits,capacity,lecturerId
```
- subtype: `LECT`, `LAB`, `PROJ`

## Menu Flow

```
main()
  └─ printMenu()
       ├─ [1] Login → authenticate() → role-based menu
       │    ├─ Student → studentMenu()
       │    ├─ Lecturer → lecturerMenu()
       │    └─ Administrator → adminMenu()
       └─ [2] Exit
```

## Dependencies

- `main.cpp` depends on: `lms.hpp`, `student.hpp`, `lecturer.hpp`, `administrator.hpp`, all report headers
- `lms.cpp` depends on: `repository.hpp`, `user.hpp`, `course.hpp`, `user_authentication_engine.hpp`
- `student.cpp`/`lecturer.cpp`/`administrator.cpp` depend on: `user.hpp`, `course.hpp`, `timetable.hpp`
- `course.cpp` depends on: `timetable.hpp`, `lecture_course.hpp`, `lab_course.hpp`, `project_course.hpp`

## Build

```bash
cd build
cmake ..
make
```

Output: `build/lms.exe`

## Runtime Notes

- Program expects `data/` directory relative to working directory
- Run from project root: `.\build\lms.exe`
- Or copy `data/` into `build/` and run from there