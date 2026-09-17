#pragma once
#include <exception>
#include <string>
using namespace std;

class DomainException : public exception {
protected:
    string message;
public:
    explicit DomainException(const string& msg) : message(msg) {}
    const char* what() const noexcept override;
};

class NotEnrolledException : public DomainException {
public:
    explicit NotEnrolledException(const string& msg) : DomainException(msg) {}
};

class SessionClosedException : public DomainException {
public:
    explicit SessionClosedException(const string& msg) : DomainException(msg) {}
};

class DuplicateAttendanceException : public DomainException {
public:
    explicit DuplicateAttendanceException(const string& msg) : DomainException(msg) {}
};

class CourseFullException : public DomainException {
public:
    explicit CourseFullException(const string& msg) : DomainException(msg) {}
};

class PrerequisiteNotMetException : public DomainException {
public:
    explicit PrerequisiteNotMetException(const string& msg) : DomainException(msg) {}
};

class TimetableClashException : public DomainException {
public:
    explicit TimetableClashException(const string& msg) : DomainException(msg) {}
};

class CorruptDataException : public DomainException {
public:
    explicit CorruptDataException(const string& msg) : DomainException(msg) {}
};

class MissingDataException : public DomainException {
public:
    explicit MissingDataException(const string& msg) : DomainException(msg) {}
};

