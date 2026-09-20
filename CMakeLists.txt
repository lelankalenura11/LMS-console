cmake_minimum_required(VERSION 3.10)
project(LMS CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror")

add_executable(lms
    src/main.cpp
    src/domain_exception.cpp
    src/user.cpp
    src/student.cpp
    src/lecturer.cpp
    src/administrator.cpp
    src/course.cpp
    src/timetable.cpp
    src/qr_token_capture.cpp
    src/file_replay_capture.cpp
    src/attendance_session.cpp
    src/attendance_record.cpp
    src/correction_entry.cpp
    src/attendance_register.cpp
    src/student_attendance_report.cpp
    src/lecturer_course_report.cpp
    src/lecturer_workload_report.cpp
    src/lecture_schedule_report.cpp
    src/eligibility_report.cpp
    src/defaulters_report.cpp
    src/capacity_utilization_report.cpp
    src/lms.cpp
    src/enrollment_engine.cpp
    src/user_authentication_engine.cpp
)

target_include_directories(lms PRIVATE include/lms)

add_custom_command(TARGET lms POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:lms>/data
    COMMENT "Copying data files to build output"
)

option(BUILD_TESTING "Build tests" OFF)

if(BUILD_TESTING)
    enable_testing()

    set(LMS_SOURCES
        src/domain_exception.cpp
        src/user.cpp
        src/student.cpp
        src/lecturer.cpp
        src/administrator.cpp
        src/course.cpp
        src/timetable.cpp
        src/qr_token_capture.cpp
        src/file_replay_capture.cpp
        src/attendance_session.cpp
        src/attendance_record.cpp
        src/correction_entry.cpp
        src/attendance_register.cpp
        src/student_attendance_report.cpp
        src/lecturer_course_report.cpp
        src/lecturer_workload_report.cpp
        src/lecture_schedule_report.cpp
        src/eligibility_report.cpp
        src/defaulters_report.cpp
        src/capacity_utilization_report.cpp
        src/lms.cpp
        src/enrollment_engine.cpp
        src/user_authentication_engine.cpp
    )

    add_executable(lms_test
        tests/smoke_test.cpp
        ${LMS_SOURCES}
    )
    target_include_directories(lms_test PRIVATE include/lms)
    add_test(NAME lms_smoke_test COMMAND lms_test)

    add_executable(lms_comprehensive_test
        tests/comprehensive_test.cpp
        ${LMS_SOURCES}
    )
    target_include_directories(lms_comprehensive_test PRIVATE include/lms)
    add_test(NAME lms_comprehensive_test COMMAND lms_comprehensive_test)
endif()

