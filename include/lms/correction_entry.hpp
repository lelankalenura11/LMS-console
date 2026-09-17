#pragma once
#include <string>
using namespace std;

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

