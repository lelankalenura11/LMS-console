# LMS (Learning Management System) — Complete System Design Documentation

> **Project:** CO2203 OOP Module — Console-based Learning Management System
> **Language:** C++17 (`-std=c++17`), compiled with `-Wall -Wextra -Werror`
> **Build:** CMake 3.10+ | Output: `build/lms.exe`
> **Persistence:** CSV files in `data/` directory (auto-copied to build output by CMake post-build step)

---

## 0. Build Configuration (`CMakeLists.txt`)

| Property | Value |
|----------|-------|
| Minimum CMake | 3.10 |
| Project name | `LMS` |
| C++ standard | 17 (required) |
| Compiler flags | `-Wall -Wextra -Werror` (treats warnings as errors) |
| Include dir | `include/lms` (via `target_include_directories`) |
| Post-build | Copies `data/` directory into build output folder |
| Testing | Opt-in via `-DBUILD_TESTING=ON` → builds `lms_test` exe + registers `lms_smoke_test` with CTest |

**Source files compiled (24 `.cpp`):**
`main`, `domain_exception`, `user`, `student`, `lecturer`, `administrator`, `course`, `timetable`, `qr_token_capture`, `file_replay_capture`, `attendance_session`, `attendance_record`, `correction_entry`, `attendance_register`, `student_attendance_report`, `lecturer_course_report`, `lecturer_workload_report`, `lecture_schedule_report`, `eligibility_report`, `defaulters_report`, `capacity_utilization_report`, `lms`, `enrollment_engine`, `user_authentication_engine`

---

## 1. Complete Class Inventory (Every Class, Every Function)

### 1.1 `LMS` — The Facade (Root Aggregator)

**Header:** `include/lms/lms.hpp` (22 lines) | **Impl:** `src/lms.cpp` (47 lines)

```cpp
class LMS {
public:
    Repository<User> users;        // file: data/users.txt
    Repository<Course> courses;    // file: data/courses.txt
    UserAuthenticationEngine authEngine;  // in-memory map<string, User*>
    LMS();
    ~LMS();
    void loadData();
    void saveData();
};
```

**Constructor (`LMS::LMS()`)** — inline in `lms.cpp` lines 9–29. Initializes the two repositories with file paths and **factory lambdas**:

- `users` repository: filename `"data/users.txt"`, factory reads first CSV field (`TYPE`):
  - `"STU"` → `Student::fromCSV(line)`
  - `"LECT"` → `Lecturer::fromCSV(line)`
  - `"ADMIN"` → `Administrator::fromCSV(line)`
  - else → `nullptr`
- `courses` repository: filename `"data/courses.txt"`, factory reads first field (`COURSE`) and second field (`subtype`):
  - `"LECT"` → `LectureCourse::fromCSV(line)`
  - `"LAB"` → `LabCourse::fromCSV(line)`
  - `"PROJ"` → `ProjectCourse::fromCSV(line)`
  - fallback → `Course::fromCSV(line)` (which returns `nullptr`)

**`~LMS()`** — defaulted (`= default`). The repositories' own destructors handle deleting all `User*` and `Course*`.

**`loadData()`** (lines 33–40):
1. `auto loadedUsers = users.load();` — reads `data/users.txt`, populates `users.items` map, returns `vector<User*>`
2. For each `u` in `loadedUsers`: `authEngine.registerUser(u)` — populates the auth `map<string, User*>` keyed by username
3. `courses.load();` — reads `data/courses.txt`, populates `courses.items` map
4. Prints `"Data loaded successfully."`

**`saveData()`** (lines 42–46):
1. `users.flushToFile();` — writes all users' `toCSV()` to `data/users.txt`
2. `courses.flushToFile();` — writes all courses' `toCSV()` to `data/courses.txt`
3. Prints `"Data saved successfully."`
> Note: `saveData()` is defined but **never called** in `main.cpp`; persistence happens incrementally via `Repository::save()`/`remove()` which call `flushToFile()` automatically.

---

### 1.2 `Repository<T>` — Generic File-Backed CRUD Template

**Header:** `include/lms/repository.hpp` (94 lines) | **Impl:** header-only (template)

```cpp
template <typename T>
class Repository {
    string filename;
    map<string, T*> items;
    using FactoryFn = T*(*)(const string&);
    FactoryFn factory;
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;

public:
    explicit Repository(const string& filename, FactoryFn factory = nullptr);
    void save(T* item);
    vector<T*> load();
    T* find(const string& key) const;
    vector<T*> getAll() const;
    bool contains(const string& key) const;
    void remove(const string& key);
    size_t size() const;
    void flushToFile();
    ~Repository();
};
```

**Constructor** (line 22–23): stores `filename` and optional `factory` function pointer.

**`save(T* item)`** (lines 25–34):
1. `key = item->getKey()`
2. If key already exists in `items`: `delete it->second` (free old), `items.erase(it)`
3. `items[key] = item` (insert new)
4. `flushToFile()` — immediately persist

**`load()`** (lines 36–50):
1. Opens `ifstream file(filename)`
2. If not open, returns empty `vector<T*>`
3. For each non-empty line: `T* item = factory ? factory(line) : nullptr`
4. If item non-null: `items[item->getKey()] = item`, push to result
5. Returns `vector<T*>` of loaded items

**`find(const string& key)` const** (lines 52–56): `map::find`, returns `T*` or `nullptr`.

**`getAll()` const** (lines 58–62): iterates `items` map, returns `vector<T*>`.

**`contains(key)` const** (lines 64–66): returns `items.find(key) != items.end()`.

**`remove(key)`** (lines 68–75):
1. Finds iterator
2. If found: `delete it->second`, `items.erase(it)`, `flushToFile()`

**`size()` const** (line 77): returns `items.size()`.

**`flushToFile()`** (lines 79–85):
1. Opens `ofstream file(filename)` (truncates)
2. For each `kv` in `items`: `file << kv.second->toCSV() << "\n"`

**`~Repository()`** (lines 87–92): for each `kv` in `items`: `delete kv.second`; then `items.clear()`.

> **Ownership semantics:** Repository owns all `T*` (created via `new` in `fromCSV`). Copy is deleted. Destructor frees everything.

---

### 1.3 `UserAuthenticationEngine`

**Header:** `include/lms/user_authentication_engine.hpp` (16 lines) | **Impl:** `src/user_authentication_engine.cpp` (22 lines)

```cpp
class UserAuthenticationEngine {
private:
    map<string, User*> userStore;
public:
    void registerUser(User* user);
    User* authenticate(const string& username, const string& password);
    User* findUser(const string& username);
};
```

**`registerUser(User* user)`** (lines 5–7): `userStore[user->getUsername()] = user;`

**`authenticate(username, password)`** (lines 9–15):
1. `auto it = userStore.find(username)`
2. If found AND `it->second->checkPassword(password)`: return `it->second`
3. Else return `nullptr`

**`findUser(username)`** (lines 17–21): lookup only, returns `User*` or `nullptr`. Used to check username uniqueness before registration.

---

### 1.4 `User` — Abstract Base Class

**Header:** `include/lms/user.hpp` (20 lines) | **Impl:** `src/user.cpp` (31 lines)

```cpp
class User {
protected:
    string username;
    string password;
public:
    User(const string& username, const string& password);
    virtual void showDashboard() = 0;          // pure virtual
    virtual bool checkPassword(const string& attempt) const;
    virtual ~User();
    const string& getUsername() const;
    const string& getPassword() const;
    virtual string getKey() const;
    virtual string toCSV() const;
    static User* fromCSV(const string& line);
};
```

**`User(username, password)`** (line 6–7): initializes both fields.

**`checkPassword(attempt)`** (line 9–11): returns `password == attempt` (plain-text comparison).

**`~User()`** (line 13): empty virtual destructor.

**`getUsername()`** (line 15): returns `const string&`.

**`getPassword()`** (line 16): returns `const string&`.

**`getKey()`** (line 18): returns `username` (used as map key in Repository).

**`toCSV()`** (lines 19–21): returns `"USER," + username + "," + password`.

**`fromCSV(line)`** (lines 23–30): splits by comma; if `< 3` fields returns `nullptr`; otherwise returns `nullptr` (base implementation never constructs — subclasses override).

---

### 1.5 `Student : public User`

**Header:** `include/lms/student.hpp` (36 lines) | **Impl:** `src/student.cpp` (72 lines)

```cpp
class Student : public User {
    friend class EnrollmentEngine;
    friend ostream& operator<<(ostream& os, const Student& s);
private:
    string name;
    string index;
    int year;
    Timetable* timetable;
    static int studentCounter;
    vector<Course*> enrolledCourses;
public:
    Student(const string& name, const string& username, const string& password, int year);
    void showDashboard() override;
    void enrol(Course& course);
    void drop(Course& course);
    void viewTimetable();
    ~Student() override;
    const string& getName() const;
    const string& getIndex() const;
    int getYear() const;
    const vector<Course*>& getEnrolledCourses() const;
    Timetable* getTimetable() const;
    string getKey() const override;
    string toCSV() const override;
    static Student* fromCSV(const string& line);
};
```

**Static field:** `int Student::studentCounter = 0;` (line 10 of .cpp) — class-level counter for index generation.

**`Student(name, username, password, year)`** (lines 12–16):
1. Calls `User(username, password)`
2. Sets `name`, `year`
3. `index = "STU-" + to_string(++studentCounter)` — auto-incrementing
4. `timetable = new Timetable()` — heap-allocated

**`showDashboard()`** (lines 18–24): prints name, index, year, enrolled course count, and each enrolled course's code + title.

**`enrol(Course& course)`** (lines 26–31):
- If `course` already in `enrolledCourses` (pointer compare), return
- Otherwise `enrolledCourses.push_back(&course)`

**`drop(Course& course)`** (lines 33–36): `find` + `erase` from `enrolledCourses` vector.

**`viewTimetable()`** (lines 38–40): if `timetable` non-null, calls `timetable->display()`.

**`~Student()`** (line 42): `delete timetable`.

**`getName()`** (line 44): returns `const string&`.

**`getIndex()`** (line 45): returns `const string&`.

**`getYear()`** (line 46): returns `int`.

**`getEnrolledCourses()`** (line 47): returns `const vector<Course*>&`.

**`getTimetable()`** (line 49): returns `Timetable*`.

**`getKey()`** (line 51): returns `username` (override).

**`toCSV()`** (lines 52–54): returns `"STU," + username + "," + password + "," + name + "," + index + "," + to_string(year)`.

**`fromCSV(line)`** (lines 56–65):
1. Split by comma into `fields`
2. If `< 6` fields, return `nullptr`
3. `Student* s = new Student(fields[3], fields[1], fields[2], stoi(fields[5]))` — note: name=fields[3], username=fields[1], password=fields[2], year=fields[5]
4. `s->index = fields[4]` — **overwrites** the auto-generated index with the CSV value (preserves original STU-XX)
5. Returns `s`

**`operator<<`** (lines 67–71): prints `"Student[name, index, Year N, Courses: X]"`.

---

### 1.6 `Lecturer : public User`

**Header:** `include/lms/lecturer.hpp` (29 lines) | **Impl:** `src/lecturer.cpp` (55 lines)

```cpp
class Lecturer : public User {
    friend ostream& operator<<(ostream& os, const Lecturer& l);
private:
    string name;
    string lecturerId;
    vector<Course*> taughtCourses;
    static int lecturerCounter;
public:
    Lecturer(const string& name, const string& username, const string& password);
    void showDashboard() override;
    void viewEnrolmentList(Course& course);
    void openAttendanceSession(TimeSlot slot);
    ~Lecturer() override;
    const string& getName() const;
    const string& getLecturerId() const;
    string getKey() const override;
    string toCSV() const override;
    static Lecturer* fromCSV(const string& line);
};
```

**Static field:** `int Lecturer::lecturerCounter = 0;` (line 33 of .cpp).

**`Lecturer(name, username, password)`** (lines 9–12):
1. Calls `User(username, password)`
2. Sets `name`
3. `lecturerId = "LECT-" + to_string(++lecturerCounter)`

**`showDashboard()`** (lines 14–18): prints name, lecturerId, taught courses count.

**`viewEnrolmentList(Course& course)`** (lines 20–22): prints course code + title header.

**`openAttendanceSession(TimeSlot slot)`** (lines 24–26): prints day + start time.

**`~Lecturer()`** (line 28): empty.

**`getName()`** (line 30): returns `const string&`.

**`getLecturerId()`** (line 31): returns `const string&`.

**`getKey()`** (line 35): returns `username`.

**`toCSV()`** (lines 36–38): returns `"LECT," + username + "," + password + "," + name + "," + lecturerId`.

**`fromCSV(line)`** (lines 40–49):
1. Split into `fields`
2. If `< 5` fields, return `nullptr`
3. `Lecturer* l = new Lecturer(fields[3], fields[1], fields[2])`
4. `l->lecturerId = fields[4]` — overwrite auto ID
5. Returns `l`

**`operator<<`** (lines 51–54): prints `"Lecturer[name, lecturerId]"`.

---

### 1.7 `Administrator : public User`

**Header:** `include/lms/administrator.hpp` (19 lines) | **Impl:** `src/administrator.cpp` (354 lines)

```cpp
class Administrator : public User {
    friend ostream& operator<<(ostream& os, const Administrator& a);
public:
    Administrator(const string& username, const string& password);
    void showDashboard() override;
    void manageUsers(LMS& lms);
    void manageCourses(LMS& lms);
    void generateReports(LMS& lms);
    ~Administrator() override;
    string getKey() const override;
    string toCSV() const override;
    static Administrator* fromCSV(const string& line);
};
```

**`Administrator(username, password)`** (line 76–77): calls `User(username, password)`.

**`showDashboard()`** (lines 79–82): prints 4-option admin dashboard menu.

**`manageUsers(LMS& lms)`** (lines 84–157) — loop until choice 5 (Back):
- **Choice 1 (List):** `lms.users.getAll()`, then `dynamic_cast` to print each as Student/Lecturer/Administrator
- **Choice 2 (Add):** type (1=Student, 2=Lecturer); Student needs `year`; checks uniqueness via `lms.authEngine.findUser(username)`; creates `new Student(...)` or `new Lecturer(...)`; calls `lms.users.save(user)` + `lms.authEngine.registerUser(user)`
- **Choice 3 (Remove):** reads username; if `lms.users.find(username)` exists, calls `lms.users.remove(username)`
- **Choice 4:** sets `choice = 5` to exit loop

**`manageCourses(LMS& lms)`** (lines 159–300) — loop until choice 6 (Back):
- **Choice 1 (List):** `lms.courses.getAll()`, prints each
- **Choice 2 (Add):** type (1=Lecture, 2=Lab, 3=Project); reads code/title/credits/capacity/lecturerId; creates appropriate subclass; calls `lms.courses.save(course)`
- **Choice 3 (Remove):** reads code; if found, `lms.courses.remove(code)` + `removeCourseTimetable(code)`
- **Choice 4 (Enter Timetable):** nested loop:
  - Lists courses, selects one
  - `course->getTimetable()->clear()` then `loadCourseTimetable(course)` from `data/timetables.txt`
  - Sub-loop: Add Slot / Remove Slot / View / Back
    - **Add:** reads day/startTime/endTime/location; `hasClash` check; `addSlot`; `saveCourseTimetable(course)`
    - **Remove:** reads slot fields; `removeSlot`; `saveCourseTimetable`
    - **View:** `course->getTimetable()->display()`

**`generateReports(LMS& lms)`** (lines 302–333) — loop until choice 8 (Back):
- Uses `unique_ptr<Report>` with `make_unique<...>()` for each report type
- Calls `report->generate(lms)` then `report->exportCSV("data/" + report->title() + ".csv")`
- Wrapped in `try/catch (const exception&)`

**`~Administrator()`** (line 335): empty.

**`getKey()`** (line 337): returns `username`.

**`toCSV()`** (lines 338–340): returns `"ADMIN," + username + "," + password`.

**`fromCSV(line)`** (lines 342–349): split; if `< 3` fields return `nullptr`; `return new Administrator(fields[1], fields[2])`.

**`operator<<`** (lines 351–354): prints `"Administrator[username]"`.

**Helper functions in administrator.cpp:**

- **`saveCourseTimetable(Course* course)`** (lines 23–41): reads `data/timetables.txt`, filters out lines for this course's code, rewrites file with only other courses' lines, then appends this course's current slots.
- **`loadCourseTimetable(Course* course)`** (lines 43–58): reads `data/timetables.txt`, for lines where code matches, calls `course->getTimetable()->addSlot(TimeSlot(...))`.
- **`removeCourseTimetable(code)`** (lines 60–74): reads file, filters out lines for that code, rewrites file.

---

### 1.8 `Course` — Abstract Base Class

**Header:** `include/lms/course.hpp` (65 lines) | **Impl:** `src/course.cpp` (128 lines)

```cpp
class Course {
    friend ostream& operator<<(ostream& os, const Course& c);
protected:
    string code;
    string title;
    int credits;
    int capacity;
    string assigned_lecturer;
    vector<Course*> prerequisites;
    Timetable* timetable;
    vector<string> enrolledStudents;
public:
    Course(const string& code, const string& title, int credits, int capacity);
    virtual void calculateGrading() = 0;
    string getCode() const;
    string getKey() const;
    int getCredits() const;
    int getCapacity() const;
    virtual string toCSV() const;
    static Course* fromCSV(const string& line);
    virtual ~Course();
    void addPrerequisite(Course* course);
    const vector<Course*>& getPrerequisites() const;
    const string& getTitle() const;
    const string& getAssignedLecturer() const;
    void setAssignedLecturer(const string& id);
    Timetable* getTimetable() const;
    void enrollStudent(const string& studentIndex);
    void dropStudent(const string& studentIndex);
    const vector<string>& getEnrolledStudents() const;
    int getCurrentEnrollment() const;
};
```

**`Course(code, title, credits, capacity)`** (lines 8–11): initializes fields; `timetable = new Timetable()`.

**`calculateGrading()`** (line 13): pure virtual; base impl is empty `{}`.

**`getCode()`** (line 15): returns `code`.

**`getCredits()`** (line 16): returns `credits`.

**`getCapacity()`** (line 17): returns `capacity`.

**`~Course()`** (line 19): `delete timetable`.

**`addPrerequisite(Course* course)`** (lines 21–23): `prerequisites.push_back(course)`.

**`getPrerequisites()`** (line 25): returns `const vector<Course*>&`.

**`getTitle()`** (line 27): returns `const string&`.

**`getAssignedLecturer()`** (line 29): returns `const string&`.

**`setAssignedLecturer(id)`** (line 31): sets `assigned_lecturer`.

**`getTimetable()`** (line 33): returns `Timetable*`.

**`enrollStudent(studentIndex)`** (lines 35–37): `enrolledStudents.push_back(studentIndex)`.

**`dropStudent(studentIndex)`** (lines 39–42): `find` + `erase` from `enrolledStudents`.

**`getEnrolledStudents()`** (line 44): returns `const vector<string>&`.

**`getCurrentEnrollment()`** (line 46): returns `static_cast<int>(enrolledStudents.size())`.

**`getKey()`** (line 48): returns `code`.

**`toCSV()`** (lines 49–51): returns `"COURSE," + code + "," + title + "," + to_string(credits) + "," + to_string(capacity) + "," + assigned_lecturer` (no subtype — base format).

**`fromCSV(line)`** (lines 53–55): returns `nullptr` (never used directly).

**`operator<<`** (lines 123–127): prints `"Course[code: title, credits, X/Y enrolled]"`.

#### `LectureCourse : public Course`

**Header:** `include/lms/course.hpp` lines 42–48 + `include/lms/lecture_course.hpp` (11 lines, redundant re-declaration)

**`LectureCourse(code, title, credits, capacity)`** (line 57): calls `Course(...)` base constructor.

**`calculateGrading()`** (lines 60–62): prints `"LectureCourse grading: 40% Midterm + 60% Final Exam"`.

**`toCSV()`** (lines 64–66): returns `"COURSE,LECT," + code + ...` (subtype `LECT`).

**`fromCSV(line)`** (lines 68–77): split into `fields`; if `< 7` return `nullptr`; `Course* c = new LectureCourse(fields[2], fields[3], stoi(fields[4]), stoi(fields[5]))`; `c->setAssignedLecturer(fields[6])`; return `c`.

#### `LabCourse : public Course`

**Header:** `include/lms/course.hpp` lines 50–56

**`LabCourse(...)`** (line 79): base constructor.

**`calculateGrading()`** (lines 82–84): prints `"LabCourse grading: 30% Lab Practical + 30% Lab Report + 40% Final Exam"`.

**`toCSV()`** (lines 86–88): subtype `LAB`.

**`fromCSV(line)`** (lines 90–99): same pattern, `new LabCourse(...)`.

#### `ProjectCourse : public Course`

**Header:** `include/lms/course.hpp` lines 58–64

**`ProjectCourse(...)`** (line 101): base constructor.

**`calculateGrading()`** (lines 104–106): prints `"ProjectCourse grading: 20% Proposal + 50% Final Project + 30% Presentation"`.

**`toCSV()`** (lines 108–110): subtype `PROJ`.

**`fromCSV(line)`** (lines 112–121): same pattern, `new ProjectCourse(...)`.

---

### 1.9 `TimeSlot` & `Timetable`

**Header:** `include/lms/timetable.hpp` (35 lines) | **Impl:** `src/timetable.cpp` (73 lines)

```cpp
class TimeSlot {
    string day;
    string startTime;
    string endTime;
    string location;
public:
    TimeSlot(const string& day, const string& startTime, const string& endTime, const string& location);
    bool operator==(const TimeSlot& other) const;
    const string& getDay() const;
    const string& getStartTime() const;
    const string& getEndTime() const;
    const string& getLocation() const;
    friend ostream& operator<<(ostream& os, const TimeSlot& ts);
};

class Timetable {
    vector<TimeSlot> slots;
public:
    void addSlot(TimeSlot slot);
    void editSlot(TimeSlot slot);
    bool hasClash(TimeSlot slot);
    void display() const;
    const vector<TimeSlot>& getSlots() const;
    void removeSlot(TimeSlot slot);
    void clear();
    friend ostream& operator<<(ostream& os, const Timetable& tt);
};
```

**`TimeSlot(day, startTime, endTime, location)`** (line 7–8): initializes all four fields.

**`operator==`** (lines 10–14) — **this is a clash/overlap check, NOT strict equality:**
```cpp
if (day != other.day) return false;
if (startTime >= other.endTime || endTime <= other.startTime) return false;
return true;
```
Returns `true` if same day AND time ranges overlap. E.g. `09:00-11:00` vs `10:00-12:00` → overlap → `true`. `09:00-11:00` vs `11:00-12:00` → `11:00 >= 11:00` is true → returns `false` (no clash, back-to-back OK).

**`getDay/getStartTime/getEndTime/getLocation`** (lines 16–19): getters.

**`operator<<`** (lines 21–24): prints `"day startTime-endTime @ location"`.

**`addSlot(slot)`** (line 26–28): `slots.push_back(slot)`.

**`editSlot(slot)`** (lines 30–37): if a slot exists with same day+startTime, replaces it; otherwise pushes new.

**`hasClash(slot)`** (lines 40–45): iterates `slots`, returns `true` if any `s == slot` (using the overlap `operator==`).

**`display()`** (lines 47–51): prints header + each slot.

**`getSlots()`** (line 53): returns `const vector<TimeSlot>&`.

**`removeSlot(slot)`** (lines 55–58): `slots.erase(remove_if(..., [&](s){ return s == slot; }), slots.end())`.

**`clear()`** (lines 60–62): `slots.clear()`.

**`operator<<`** (lines 64–71): prints `"Timetable[slot1, slot2, ...]"`.

---

### 1.10 `AttendanceCapture` — Abstract Strategy Interface

**Header:** `include/lms/attendance_capture.hpp` (12 lines) | **Impl:** none (interface)

```cpp
class AttendanceCapture {
public:
    virtual void beginSession() = 0;
    virtual void captureNext() = 0;
    virtual void endSession() = 0;
    virtual ~AttendanceCapture() {}
};
```

Pure virtual interface. This is the **Dependency Inversion** target.

---

### 1.11 `QRTokenCapture : public AttendanceCapture`

**Header:** `include/lms/qr_token_capture.hpp` (21 lines) | **Impl:** `src/qr_token_capture.cpp` (38 lines)

```cpp
class QRTokenCapture : public AttendanceCapture {
    string token;
    string sessionId;
public:
    string generateToken();
    void validateToken();
    void beginSession() override;
    void captureNext() override;
    void endSession() override;
    void setSessionId(const string& id) { sessionId = id; }
    const string& getToken() const { return token; }
};
```

**`generateToken()`** (lines 9–18):
1. `auto now = chrono::system_clock::now()`
2. `auto time_t = chrono::system_clock::to_time_t(now)`
3. `stringstream ss; ss << sessionId << "_" << put_time(localtime(&time_t), "%Y%m%d%H%M%S")`
4. `hash<string> hasher; size_t h = hasher(ss.str())`
5. `token = "QR-" + ss.str() + "-" + to_string(h % 100000)`
6. Returns `token`

**`validateToken()`** (lines 20–22): if `token.empty()`, throws `runtime_error("Token not generated")`.

**`beginSession()`** (lines 24–27): calls `generateToken()`, prints `"QR session started, token: <token>"`.

**`captureNext()`** (lines 29–31): calls `validateToken()`, prints `"QR scan captured"`.

**`endSession()`** (lines 33–37): prints `"QR session ended"`, `token.clear()`.

**`setSessionId(id)`** (line 18): setter for `sessionId`.

**`getToken()`** (line 19): getter.

---

### 1.12 `FileReplayCapture : public AttendanceCapture`

**Header:** `include/lms/file_replay_capture.hpp` (20 lines) | **Impl:** `src/file_replay_capture.cpp` (33 lines)

```cpp
class FileReplayCapture : public AttendanceCapture {
    string filename;
    ifstream file;
    vector<string> pendingEvents;
    size_t currentIndex;
public:
    explicit FileReplayCapture(const string& filename);
    void beginSession() override;
    void captureNext() override;
    void endSession() override;
};
```

**`FileReplayCapture(filename)`** (lines 6–7): stores `filename`, `currentIndex(0)`.

**`beginSession()`** (lines 9–13): `file.open(filename)`; if not open throws `runtime_error("Cannot open replay file: " + filename)`; `currentIndex = 0`; prints message.

**`captureNext()`** (lines 16–25): if not open throws; `getline(file, line)`; if EOF throws `runtime_error("No more events in replay file")`; else prints `"Replayed: <line>"`, `pendingEvents.push_back(line)`, `currentIndex++`.

**`endSession()`** (lines 28–32): if open, `file.close()`; prints event count; `pendingEvents.clear()`.

---

### 1.13 `AttendanceSession`

**Header:** `include/lms/attendance_session.hpp` (21 lines) | **Impl:** `src/attendance_session.cpp` (24 lines)

```cpp
class AttendanceSession {
    string sessionId;
    string courseId;
    bool isOpen;
    int duration;
    AttendanceCapture* capture;
public:
    AttendanceSession(const string& sessionId, const string& courseId, AttendanceCapture* capture, int duration = 60);
    void open();
    void close();
    bool getIsOpen() const;
    const string& getSessionId() const;
    const string& getCourseId() const;
    AttendanceCapture* getCapture() const;
};
```

**Constructor** (lines 5–6): initializes `sessionId`, `courseId`, `isOpen(false)`, `duration(duration)`, `capture(capture)`.

> **Key design point:** Constructor takes `AttendanceCapture*` (abstract base pointer). To swap QR for file replay, only the argument changes.

**`open()`** (lines 8–12): `isOpen = true`; if `capture` non-null, `capture->beginSession()`; prints session opened message.

**`close()`** (lines 14–18): if `capture` non-null, `capture->endSession()`; `isOpen = false`; prints session closed.

**`getIsOpen()`** (line 20): returns `isOpen`.

**`getSessionId()`** (line 21): returns `sessionId`.

**`getCourseId()`** (line 22): returns `courseId`.

**`getCapture()`** (line 23): returns `capture`.

---

### 1.14 `AttendanceRecord`

**Header:** `include/lms/attendance_record.hpp` (24 lines) | **Impl:** `src/attendance_record.cpp` (30 lines)

```cpp
class Student;  // forward declaration

class AttendanceRecord {
    string recordId;
    Student* studentId;
    string timestamp;
    string status;
    string capturedBy;
public:
    AttendanceRecord(const string& recordId, Student* studentId, const string& timestamp, const string& status, const string& capturedBy);
    const string& getRecordId() const;
    Student* getStudent() const;
    const string& getTimestamp() const;
    const string& getStatus() const;
    const string& getCapturedBy() const;
    string toCSV() const;
    static AttendanceRecord* fromCSV(const string& line, void* studentStore);
};
```

**Constructor** (lines 8–10): initializes all five fields.

**Getters** (lines 12–16): `getRecordId`, `getStudent`, `getTimestamp`, `getStatus`, `getCapturedBy`.

**`toCSV()`** (lines 18–20): returns `"ATT_RECORD," + recordId + "," + (studentId ? studentId->getIndex() : "") + "," + timestamp + "," + status + "," + capturedBy`.

**`fromCSV(line, studentStore)`** (lines 22–29): split; if `< 6` return `nullptr`; `return new AttendanceRecord(fields[1], nullptr, fields[3], fields[4], fields[5])`. Note: `studentStore` parameter is unused.

---

### 1.15 `CorrectionEntry`

**Header:** `include/lms/correction_entry.hpp` (15 lines) | **Impl:** `src/correction_entry.cpp` (24 lines)

```cpp
class CorrectionEntry {
    string correctionId;
    string originalId;
public:
    CorrectionEntry(const string& correctionId, const string& originalId);
    const string& getCorrectionId() const;
    const string& getOriginalId() const;
    string toCSV() const;
    static CorrectionEntry* fromCSV(const string& line);
};
```

**Constructor** (lines 6–8): initializes both fields.

**Getters** (lines 10–11): `getCorrectionId`, `getOriginalId`.

**`toCSV()`** (lines 13–14): returns `"CORRECTION," + correctionId + "," + originalId`.

**`fromCSV(line)`** (lines 16–23): split; if `< 3` return `nullptr`; `return new CorrectionEntry(fields[1], fields[2])`.

---

### 1.16 `AttendanceRegister`

**Header:** `include/lms/attendance_register.hpp` (23 lines) | **Impl:** `src/attendance_register.cpp` (37 lines)

```cpp
class AttendanceRegister {
    vector<AttendanceSession> sessions;
    vector<AttendanceRecord> records;
    vector<CorrectionEntry> corrections;
public:
    void addSession(AttendanceSession session);
    void addRecord(AttendanceRecord record);
    void addCorrection(CorrectionEntry entry);
    float calculatePercentage();
    void generateReport();
    const vector<AttendanceSession>& getSessions() const;
    const vector<AttendanceRecord>& getRecords() const;
};
```

**`addSession(session)`** (line 6–8): `sessions.push_back(session)`.

**`addRecord(record)`** (line 10–12): `records.push_back(record)`.

**`addCorrection(entry)`** (line 14–16): `corrections.push_back(entry)`.

**`calculatePercentage()`** (lines 18–25): if `records.empty()` return `0.0f`; count records where `r.getStatus() == "present"`; return `(present / records.size()) * 100.0f`.

**`generateReport()`** (lines 27–33): prints total sessions, total records, attendance percentage, corrections count.

**`getSessions()`** (line 35): returns `const vector<AttendanceSession>&`.

**`getRecords()`** (line 36): returns `const vector<AttendanceRecord>&`.

---

### 1.17 `EnrollmentEngine`

**Header:** `include/lms/enrollment_engine.hpp` (14 lines) | **Impl:** `src/enrollment_engine.cpp` (38 lines)

```cpp
class EnrollmentEngine {
public:
    static void enrolStudent(Student& student, Course& course);
    static void dropStudent(Student& student, Course& course);
};
```

**`enrolStudent(student, course)`** (lines 8–32) — 5-step validation:
1. **Duplicate check:** for each `c` in `student.getEnrolledCourses()`, if `c == &course` return (already enrolled)
2. **Capacity check:** if `course.getCurrentEnrollment() >= course.getCapacity()`, throw `CourseFullException("Course " + course.getCode() + " is full")`
3. **Prerequisite check:** for each `prereq` in `course.getPrerequisites()`, check if student is enrolled in it; if not found, throw `PrerequisiteNotMetException("Missing prerequisite: " + prereq->getCode() + " for " + course.getCode())`
4. **Timetable clash check:** for each `slot` in `course.getTimetable()->getSlots()`, if `student.getTimetable()->hasClash(slot)`, throw `TimetableClashException("Timetable clash detected for " + course.getCode())`
5. **Success:** `student.enrol(course)` (adds to student's `enrolledCourses` vector); `course.enrollStudent(student.getIndex())` (adds index string to course's `enrolledStudents` vector)

**`dropStudent(student, course)`** (lines 34–37): `student.drop(course)` (removes from student's vector); `course.dropStudent(student.getIndex())` (removes from course's enrolled list)

---

### 1.18 `DomainException` Hierarchy

**Header:** `include/lms/domain_exception.hpp` (53 lines) | **Impl:** `src/domain_exception.cpp` (7 lines)

```cpp
class DomainException : public exception {
protected:
    string message;
public:
    explicit DomainException(const string& msg) : message(msg) {}
    const char* what() const noexcept override;
};
```

**`what()`** (line 4): returns `message.c_str()`.

All subclasses are single-line: `explicit SubType(const string& msg) : DomainException(msg) {}`

| Exception Class | Purpose | Raised In |
|----------------|---------|-----------|
| `NotEnrolledException` | Student not enrolled in course | (potential use) |
| `SessionClosedException` | Attendance session already closed | (potential use) |
| `DuplicateAttendanceException` | Student already marked present | (potential use) |
| `CourseFullException` | Course at capacity | `EnrollmentEngine::enrolStudent` — capacity check |
| `PrerequisiteNotMetException` | Missing prerequisite course | `EnrollmentEngine::enrolStudent` — prereq check |
| `TimetableClashException` | Time slot conflict | `EnrollmentEngine::enrolStudent` — clash check |
| `CorruptDataException` | Malformed CSV/data | (potential use) |
| `MissingDataException` | Required data absent | (potential use) |

---

### 1.19 `Report` Abstract Base & Support Structs

**Header:** `include/lms/report.hpp` (39 lines) | **Impl:** none (abstract)

```cpp
struct Row {
    vector<string> cells;
    Row() = default;
    explicit Row(vector<string> c) : cells(move(c)) {}
};

struct CourseSummary {
    string code;
    string title;
    int enrolled;
    int capacity;
};

struct Entry {
    string day;
    string startTime;
    string endTime;
    string location;
    string courseCode;
};

enum class Period { DAILY, WEEKLY, MONTHLY };

class Report {
public:
    virtual void generate(LMS& lms) = 0;
    virtual void exportCSV(const string& path) = 0;
    virtual string title() const = 0;
    virtual ~Report() {}
};
```

**`Row`**: `cells` vector of strings. Constructor takes `vector<string>` via move semantics.

**`CourseSummary`**: simple struct for course enrollment stats.

**`Entry`**: represents a schedule entry (day/startTime/endTime/location/courseCode).

**`Period`**: enum for report time periods (DAILY=0, WEEKLY=1, MONTHLY=2).

**`Report`**: abstract base with three pure virtual methods: `generate(LMS&)`, `exportCSV(path)`, `title()`. Virtual destructor.

---

### 1.20 Seven Concrete Report Classes

All include `lms.hpp`, `report.hpp`, and relevant domain headers.

#### `StudentAttendanceReport`
**Header:** `src/student_attendance_report.cpp` (52 lines)

```cpp
class StudentAttendanceReport : public Report {
    string studentId;                    // e.g. "STU-1"
    vector<CourseSummary> courseSummaries;
public:
    explicit StudentAttendanceReport(const string& studentId);
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
    void displayFor(class Student& student);
};
```

- **Constructor** (line 10): stores `studentId`
- **`generate(LMS&)`** (lines 13–32): clears `courseSummaries`; iterates `lms.users.getAll()`, finds a `Student*` where `u->getKey() == studentId`; for each enrolled course, builds a `CourseSummary{code, title, enrolled, capacity}`; if no match, returns without populating
- **`exportCSV(path)`** (lines 34–40): writes `"Code,Title,Enrolled,Capacity\n"` + each summary's fields
- **`title()`** (line 42): returns `"Student Attendance Report - " + studentId`
- **`displayFor(Student&)`** (lines 46–50): prints title + each course summary as `"code title (X/Y)\n"`

#### `LecturerCourseReport`
**Header:** `src/lecturer_course_report.cpp` (35 lines)

```cpp
class LecturerCourseReport : public Report {
    vector<Row> rows;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **`generate`** (lines 9–18): iterates `lms.courses.getAll()`; for each course builds `Row{code, title, assignedLecturer, to_string(currentEnrollment), to_string(capacity)}`
- **`exportCSV`** (lines 20–30): writes `"Code,Title,Lecturer,Enrolled,Capacity\n"` + rows (comma-joined cells)
- **`title()`** (line 32): returns `"Lecturer Course Report"`

#### `LecturerWorkloadReport`
**Header:** `src/lecturer_workload_report.cpp` (36 lines)

```cpp
class LecturerWorkloadReport : public Report {
    vector<Row> rows;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **`generate`** (lines 10–23): uses `map<string, int> workload`; for each course, adds `credits` to `workload[assignedLecturer]`; converts map to rows
- **`exportCSV`** (lines 25–31): writes `"LecturerID,TotalCredits\n"` + rows
- **`title()`** (line 33): returns `"Lecturer Workload Report"`

#### `LectureScheduleReport`
**Header:** `src/lecture_schedule_report.cpp` (43 lines)

```cpp
class LectureScheduleReport : public Report {
    Period period;
    vector<Entry> entries;
    time_t today;
public:
    LectureScheduleReport(Period period = Period::WEEKLY);
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **Constructor** (line 10): sets `period`, initializes `today = time(nullptr)`
- **`generate`** (lines 13–30): iterates `lms.courses.getAll()`; for each course, iterates its timetable slots; builds `Entry{day, startTime, endTime, location, courseCode}` for each slot
- **`exportCSV`** (lines 32–38): writes `"Day,StartTime,EndTime,Location,CourseCode\n"` + entries
- **`title()`** (line 40): returns `"Lecture Schedule Report"`

#### `EligibilityReport`
**Header:** `src/eligibility_report.cpp` (39 lines)

```cpp
class EligibilityReport : public Report {
    vector<Row> rows;
    double attendanceThreshold = 75.0;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **`generate`** (lines 10–22): iterates `lms.courses.getAll()`; for each enrolled student index in each course, builds `Row{courseCode, studentIndex, to_string(threshold), "Eligible"}`
- **`exportCSV`** (lines 24–34): writes `"Course,Student,Threshold,Status\n"` + rows
- **`title()`** (line 36): returns `"Eligibility Report"`

#### `DefaultersReport`
**Header:** `src/defaulters_report.cpp` (39 lines)

```cpp
class DefaultersReport : public Report {
    vector<Row> rows;
    double threshold = 75.0;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **`generate`** (lines 10–22): iterates `lms.users.getAll()`; for each `Student*` (via `dynamic_cast`), for each enrolled course, builds `Row{studentIndex, courseCode, to_string(threshold), "Defaulter"}`
- **`exportCSV`** (lines 24–34): writes `"Student,Code,Threshold,Status\n"` + rows
- **`title()`** (line 36): returns `"Defaulters Report"`

#### `CapacityUtilizationReport`
**Header:** `src/capacity_utilization_report.cpp` (40 lines)

```cpp
class CapacityUtilizationReport : public Report {
    vector<Row> rows;
public:
    void generate(LMS& lms) override;
    void exportCSV(const string& path) override;
    string title() const override;
};
```

- **`generate`** (lines 9–23): iterates `lms.courses.getAll()`; for each, calculates `util = (enrolled / capacity) * 100.0`; builds `Row{code, title, to_string(enrolled), to_string(capacity), to_string(util) + "%"}`
- **`exportCSV`** (lines 25–35): writes `"Code,Title,Enrolled,Capacity,Utilization\n"` + rows
- **`title()`** (line 37): returns `"Capacity Utilization Report"`

---

## 2. Complete Data Files

### `data/users.txt` (28 lines)

Format: `TYPE,username,password,name,extra...`

```
ADMIN,aeonix,pass123
STU,david,pass_s01,David Lee,STU-1,1
STU,emma,pass_s02,Emma Wilson,STU-2,2
LECT,frank,lect_f1,Dr. Frank Miller,LECT-1
... (total: 1 admin, 5 lecturers, 22 students)
```

- `ADMIN` → `Administrator(username, password)`
- `STU` → `Student(name=field[3], username=field[1], password=field[2], year=stoi(field[5]))`; index overwritten from `field[4]`
- `LECT` → `Lecturer(name=field[3], username=field[1], password=field[2])`; lecturerId overwritten from `field[4]`

### `data/courses.txt` (5 lines)

Format: `COURSE,subtype,code,title,credits,capacity,lecturerId`

```
COURSE,LECT,CS301,Data Structures,3,50,LECT-1
COURSE,LECT,CS302,Algorithms,3,45,LECT-2
COURSE,LAB,CS301L,Data Structures Lab,1,25,LECT-3
COURSE,PROJ,CS401,Web Development Project,4,15,LECT-4
COURSE,LECT,MATH301,Differential Equations,3,35,LECT-5
```

### `data/timetables.txt` (9 lines)

Format: `courseCode,day,startTime,endTime,location`

Each course typically has 2 time slots (one per week).

---

## 3. Complete Flow Documentation

### Flow 1: Program Startup & CSV Loading

```
main()                                       // src/main.cpp line 317
  │
  ├─ LMS lms;                               // lms.cpp constructor: builds repositories with factory lambdas
  │    ├─ users("data/users.txt", STU|LECT|ADMIN factory)
  │    └─ courses("data/courses.txt", LECT|LAB|PROJ factory)
  │
  ├─ lms.loadData();                         // ← LOAD FLOW
  │    ├─ vector<User*> loadedUsers = users.load()    // reads users.txt line by line
  │    │    │  For each line:
  │    │    │    1. Parse TYPE field
  │    │    │    2. Dispatch to subclass fromCSV()  ──┐
  │    │    │       "STU"  → Student::fromCSV()     │
  │    │    │       "LECT" → Lecturer::fromCSV()    │
  │    │    │       "ADMIN"→ Administrator::fromCSV()│
  │    │    │    3. Store in users.items[username] ◄──┘
  │    │    └─ Returns vector of all User*
  │    │
  │    ├─ for each user: authEngine.registerUser(u)  // populates auth map
  │    │
  │    └─ courses.load()                          // reads courses.txt line by line
  │         │  For each line:
  │         │    1. Parse COURSE + subtype
  │         │    2. Dispatch to subclass fromCSV()  ──┐
  │         │       "LECT" → LectureCourse::fromCSV() │
  │         │       "LAB"  → LabCourse::fromCSV()    │
  │         │       "PROJ" → ProjectCourse::fromCSV()│
  │         │    3. Store in courses.items[code] ◄─────┘
  │         └─ (no auth registration needed)
  │
  └─ printMainMenu()                          // main.cpp line 30
```

### Flow 2: Authentication

```
User picks: 1 (Admin) / 2 (Student) / 3 (Lecturer)
from main menu
  │
  ├─ [Admin] printAdminAuthMenu()
  │    ├─ 1. adminRegister(lms)              // main.cpp lines 35-60
  │    │    ├─ Read name, username, password
  │    │    ├─ If authEngine.findUser(username) exists → "Username already exists"
  │    │    ├─ new Administrator(username, password)
  │    │    ├─ lms.users.save(user)         // flushToFile() → writes to data/users.txt
  │    │    ├─ lms.authEngine.registerUser(user)
  │    │    └─ Return user (auto-logged in)
  │    └─ 2. adminLogin(lms)                   // main.cpp lines 62-84
  │         ├─ Read username, password
  │         ├─ authEngine.authenticate(...)  // map lookup + checkPassword()
  │         ├─ dynamic_cast<Administrator*>(user) to verify role
  │         └─ Return user or nullptr
  │
  ├─ [Student] studentLogin(lms)              // main.cpp lines 86-108
  │    ├─ Read username, password
  │    ├─ authEngine.authenticate(...)
  │    ├─ dynamic_cast<Student*>(user) to verify role
  │    └─ Return user or nullptr
  │
  └─ [Lecturer] lecturerLogin(lms)            // main.cpp lines 110-132
       ├─ Read username, password
       ├─ authEngine.authenticate(...)
       ├─ dynamic_cast<Lecturer*>(user) to verify role
       └─ Return user or nullptr
```

**Polymorphic dispatch:** `dynamic_cast` is used to verify the authenticated `User*` points to the correct subclass before entering the role-specific menu. This is the runtime type-checking mechanism.

### Flow 3: Student Menu — Enroll in Course

```
studentMenu(lms, student)                      // main.cpp lines 134-182
  │
  └─ Choice 1: Enrol in Course
     ├─ Read course code string
     ├─ Course* course = lms.courses.find(code)   // Repository<User>::find
     │   (uses course->getKey() == code as map lookup)
     ├─ If null → throw runtime_error("Course not found")
     └─ EnrollmentEngine::enrolStudent(*student, *course)   // enrollment_engine.cpp lines 8-32
        ├─ Step 1: Duplicate check — already in enrolledCourses? → silent return
        ├─ Step 2: Capacity check — currentEnrollment >= capacity?
        │   → throw CourseFullException
        ├─ Step 3: Prerequisite check — for each prereq:
        │   Is prereq in student's enrolledCourses? If not → throw PrerequisiteNotMetException
        ├─ Step 4: Timetable clash check — for each slot in course's timetable:
        │   student's timetable.hasClash(slot)? → throw TimetableClashException
        └─ Step 5: Success
           ├─ student.enrol(course)           // adds &course to enrolledCourses vector
           └─ course.enrollStudent(student.getIndex())  // adds "STU-X" string to course's enrolledStudents
```

> **Exception handling:** the entire `switch` block is wrapped in `try { ... } catch (const DomainException& e) { cout << "Error: " << e.what() << "\n"; } catch (const exception& e) { ... }`. This catches validation errors at the UI boundary and displays them, then continues the menu loop.

### Flow 4: Student Menu — All Choices

| Choice | Action | Key Calls |
|--------|--------|-----------|
| 1 | Enrol | `lms.courses.find(code)` → `EnrollmentEngine::enrolStudent()` |
| 2 | Drop | `lms.courses.find(code)` → `EnrollmentEngine::dropStudent()` |
| 3 | View Timetable | `student->viewTimetable()` → `timetable->display()` |
| 4 | View Dashboard | `student->showDashboard()` — **virtual call** |
| 5 | Logout | breaks loop |

### Flow 5: Lecturer Menu — All Choices

| Choice | Action | Key Calls |
|--------|--------|-----------|
| 1 | View Enrolment List | Read code → `courses.find()` → `lecturer->viewEnrolmentList(*course)` |
| 2 | Open Attendance Session | `courses.find()` → get `slots[0]` → create `QRTokenCapture` → create `AttendanceSession(..., &qr)` → `session.open()` → `qr.captureNext()` ×2 → `session.close()` |
| 3 | View Dashboard | `lecturer->showDashboard()` — **virtual call** |
| 4 | View Courses | `lms.courses.getAll()`, print each via `operator<<` |
| 5 | Logout | breaks loop |

**The Attendance Session sub-flow (Choice 2) in detail:**
```
lecturerMenu → Choice 2
  ├─ lms.courses.find(code)
  ├─ course->getTimetable()->getSlots()  // from data/timetables.txt
  ├─ if empty → "No timetable slots"
  ├─ TimeSlot slot = slots[0]
  ├─ QRTokenCapture qr;                   // concrete strategy
  ├─ qr.setSessionId(code + "_" + lecturerId)
  ├─ AttendanceSession session(code + "_att", code, &qr)  // abstract capture pointer
  ├─ lecturer->openAttendanceSession(slot)
  ├─ session.open()                        // isOpen=true; qr.beginSession() → generateToken()
  ├─ qr.captureNext()                      // validateToken(); "QR scan captured"
  ├─ qr.captureNext()
  ├─ session.close()                       // qr.endSession(); isOpen=false
  └─ "Attendance session completed"
```

### Flow 6: Administrator Menu — All Choices

| Choice | Action | Key Calls |
|--------|--------|-----------|
| 1 | Manage Users | `admin->manageUsers(lms)` |
| 2 | Manage Courses | `admin->manageCourses(lms)` |
| 3 | Generate Reports | 7-choice report sub-menu → `make_unique<ReportType>()` → `report->generate(lms)` → `report->exportCSV(...)` |
| 4 | View Dashboard | `admin->showDashboard()` — **virtual call** |
| 5 | View All Users | `lms.users.getAll()`, `dynamic_cast` to print each |
| 6 | Logout | breaks loop |

**Manage Users sub-flow:**
```
manageUsers(lms)
  ├─ List (1): getAll() → dynamic_cast<Student*> / <Lecturer*> / <Administrator*> → cout <<
  ├─ Add (2): type (1=Student/2= Lecturer); for Student, also read year;
  │   findUser(username) uniqueness check;
  │   new Student(...) or new Lecturer(...);
  │   lms.users.save(user) → Repository::flushToFile();
  │   authEngine.registerUser(user);
  └─ Remove (3): findUser → lms.users.remove(username) → delete + erase + flushToFile
```

**Manage Courses sub-flow:**
```
manageCourses(lms)
  ├─ List (1): getAll() → cout <<
  ├─ Add (2): type (1=Lecture/2=Lab/3=Project); new LectureCourse/LabCourse/ProjectCourse;
  │   save(course) → flushToFile
  ├─ Remove (3): find(code) → remove(code) + removeCourseTimetable(code)
  └─ Enter Timetable (4): nested loop
     ├─ List courses → select
     ├─ course->getTimetable()->clear()
     ├─ loadCourseTimetable(course) from data/timetables.txt
     ├─ Sub-loop: Add Slot / Remove Slot / View / Back
     │   Add: check hasClash → addSlot → saveCourseTimetable
     │   Remove: removeSlot → saveCourseTimetable
     │   View: timetable->display()
```

**Generate Reports sub-flow:**
```
adminMenu → Choice 3
  ├─ Print 7 report types
  ├─ Read rChoice
  ├─ unique_ptr<Report> report = make_unique<ReportType>()
  │   (polymorphic assignment — Report base pointer, concrete subclass)
  ├─ report->generate(lms)    // virtual dispatch — each report's own generate()
  ├─ report->exportCSV("data/" + report->title() + ".csv")
  └─ Print report title
```

---

## 4. Design Patterns Catalog

| Pattern | Classes Involved | Implementation |
|---------|-----------------|----------------|
| **Factory Method** | `Repository<T>`, `User::fromCSV`, `Course::fromCSV`, `Student::fromCSV`, `Lecturer::fromCSV`, `Administrator::fromCSV`, `LectureCourse::fromCSV`, `LabCourse::fromCSV`, `ProjectCourse::fromCSV` | Static `fromCSV()` methods; `Repository` uses a `FactoryFn` function pointer to dispatch to the correct subclass constructor based on CSV type tag |
| **Template / Generic** | `Repository<T>` | Single template class manages any `T` with `getKey()`, `toCSV()` methods — works for both `User` and `Course` hierarchies |
| **Strategy** | `AttendanceCapture`, `QRTokenCapture`, `FileReplayCapture` | `AttendanceSession` holds an `AttendanceCapture*` pointer; swap between QR token generation or file replay by changing the concrete strategy instance |
| **Dependency Inversion** | `AttendanceSession → AttendanceCapture`, `EnrollmentEngine → Student/Course`, `main.cpp → LMS` | High-level `AttendanceSession` depends on abstract `AttendanceCapture` base class, not concrete `QRTokenCapture`. `AttendanceSession` constructor takes `AttendanceCapture*` |
| **Polymorphism (Virtual)** | `User::showDashboard()`, `Course::calculateGrading()`, `Report::generate/exportCSV/title` | `showDashboard()` is pure virtual — each role (Student/Lecturer/Administrator) provides its own implementation. Reports use `unique_ptr<Report>` with `make_unique<>` for polymorphic creation |
| **Facade** | `LMS` class | Aggregates `Repository<User>`, `Repository<Course>`, and `UserAuthenticationEngine` into a single interface object passed to all menu functions |
| **Composite** (conceptual) | `Course → Timetable → TimeSlot`; `Course → AttendanceRegister → AttendanceSession → AttendanceRecord → CorrectionEntry` | Course owns a Timetable which owns TimeSlots. Attendance hierarchy chains through Register → Session → Record → Correction |
| **Domain Exception** | `DomainException` hierarchy | Base `DomainException(msg)` with 8 subclasses for specific domain errors. Thrown in domain layer (enrollment engine, capture), caught at UI boundary (main.cpp catch blocks) |
| **RAII / Ownership** | `Repository<T>` destructor, `Student::~Student`, `Course::~Course`, `unique_ptr<Report>` | Repositories delete all owned pointers on destruction. `Student` and `Course` delete their `Timetable*`. Reports use `unique_ptr` for automatic cleanup |

---

## 5. Memory Management Model

1. **`Repository<T>`** owns all `T*` via `new` in `fromCSV()`. Destructor calls `delete` on every item. `save()` and `remove()` also `delete` old entries.

2. **`LMS`** owns two `Repository` instances (value members, destructed automatically). The `authEngine` holds non-owning raw `User*` pointers (same objects as in the repository).

3. **`Student`** owns `timetable` (heap-allocated `Timetable*`), deleted in destructor.

4. **`Course`** owns `timetable` (heap-allocated `Timetable*`), deleted in destructor.

5. **Admin-created objects** (new users, new courses, new reports) are explicitly owned:
   - New users: saved via `lms.users.save()` → repository takes ownership
   - New courses: saved via `lms.courses.save()` → repository takes ownership
   - Reports: `unique_ptr<Report>` auto-deletes

6. **`AttendanceSession`** holds a non-owning `AttendanceCapture*` (stack-allocated `QRTokenCapture qr` in main.cpp).

---

## 6. Notable Behaviors & Edge Cases

1. **`TimeSlot::operator==` is an overlap check**, not equality. This means `removeSlot` uses overlap semantics — removing a slot removes ALL overlapping slots. This is intentional for clash detection but could cause surprising behavior for exact removal.

2. **`User::fromCSV` base returns `nullptr`** — it's never called directly; the factory lambda dispatches to subclass `fromCSV` first. The fallback `Course::fromCSV` also returns `nullptr`.

3. **Auto-generated IDs are overwritten on load** — `Student::fromCSV` constructs with auto-incremented `STU-N`, then overwrites with the CSV value. Same for `Lecturer::fromCSV` with `LECT-N`. This preserves original IDs across save/load cycles.

4. **`saveData()` is defined but never called** — persistence is automatic via `flushToFile()` in every `save()` and `remove()` call. The method exists as a manual sync point but the design is incrementally persistent.

5. **`StudentAttendanceReport` requires a student ID** — the constructor takes a `studentId` string but in `main.cpp` it's called with `""` (empty). The `generate()` method searches for a student with `getKey() == ""`, which won't match any real student, so the report will produce empty output. This is a known design gap.

6. **`AttendanceRecord::fromCSV`** accepts a `void* studentStore` parameter that is **never used** — it's a placeholder for future student lookup by index.

7. **CMakeLists copies `data/` to build output** — the `add_custom_command` with `POST_BUILD` ensures `build/data/courses.txt` exists when running `build/lms.exe` directly from the build directory.

8. **The `lecture_course.hpp` file redeclares `LectureCourse`** — it includes `course.hpp` and then re-declares the class. This is redundant since `course.hpp` already declares all three course subclasses. It's harmless but unnecessary.

9. **No input validation on numeric fields** — `stoi(fields[5])` for year/credits/capacity will throw `invalid_argument` if the CSV field isn't a valid integer.

10. **Thread-unsafe static counters** — `Student::studentCounter` and `Lecturer::lecturerCounter` are static `int`, not thread-safe. The system is single-threaded so this is fine.

---

## 7. Complete File Reference

| Category | Header | Source | Role |
|----------|--------|--------|------|
| Core | `lms.hpp` | `lms.cpp` | Facade, data loading |
| Persistence | `repository.hpp` | (template, header-only) | Generic file-backed CRUD |
| Auth | `user_authentication_engine.hpp` | `user_authentication_engine.cpp` | In-memory auth map |
| User | `user.hpp` | `user.cpp` | Base User (abstract) |
| User | `student.hpp` | `student.cpp` | Student role |
| User | `lecturer.hpp` | `lecturer.cpp` | Lecturer role |
| User | `administrator.hpp` | `administrator.cpp` | Admin role |
| Course | `course.hpp` | `course.cpp` | Base + 3 subclasses |
| Course | `lecture_course.hpp` | — (in course.cpp) | Redundant redeclaration |
| Timetable | `timetable.hpp` | `timetable.cpp` | TimeSlot + Timetable |
| Enrollment | `enrollment_engine.hpp` | `enrollment_engine.cpp` | Enrol/drop logic |
| Exceptions | `domain_exception.hpp` | `domain_exception.cpp` | Exception hierarchy |
| Attendance | `attendance_capture.hpp` | — | Abstract capture interface |
| Attendance | `qr_token_capture.hpp` | `qr_token_capture.cpp` | QR strategy |
| Attendance | `file_replay_capture.hpp` | `file_replay_capture.cpp` | File replay strategy |
| Attendance | `attendance_session.hpp` | `attendance_session.cpp` | Session controller |
| Attendance | `attendance_register.hpp` | `attendance_register.cpp` | Register of records |
| Attendance | `attendance_record.hpp` | `attendance_record.cpp` | Individual record |
| Attendance | `correction_entry.hpp` | `correction_entry.cpp` | Correction entry |
| Reports | `report.hpp` | — | Abstract Report base |
| Reports | `student_attendance_report.hpp` | `student_attendance_report.cpp` | Report #1 |
| Reports | `lecturer_course_report.hpp` | `lecturer_course_report.cpp` | Report #2 |
| Reports | `lecturer_workload_report.hpp` | `lecturer_workload_report.cpp` | Report #3 |
| Reports | `lecture_schedule_report.hpp` | `lecture_schedule_report.cpp` | Report #4 |
| Reports | `eligibility_report.hpp` | `eligibility_report.cpp` | Report #5 |
| Reports | `defaulters_report.hpp` | `defaulters_report.cpp` | Report #6 |
| Reports | `capacity_utilization_report.hpp` | `capacity_utilization_report.cpp` | Report #7 |
| Main | — | `main.cpp` | Entry point, menus |
| Test | — | `tests/smoke_test.cpp` | Smoke tests (8 assertions) |