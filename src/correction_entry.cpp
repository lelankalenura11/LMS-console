#include "correction_entry.hpp"
#include <sstream>
#include <vector>
using namespace std;

CorrectionEntry::CorrectionEntry(const string& correctionId, const string& originalId)
    : correctionId(correctionId), originalId(originalId) {}

const string& CorrectionEntry::getCorrectionId() const { return correctionId; }
const string& CorrectionEntry::getOriginalId() const { return originalId; }

string CorrectionEntry::toCSV() const {
    return "CORRECTION," + correctionId + "," + originalId;
}

CorrectionEntry* CorrectionEntry::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 3) return nullptr;
    return new CorrectionEntry(fields[1], fields[2]);
}

