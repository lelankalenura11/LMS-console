#pragma once
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <functional>
using namespace std;

template <typename T>
class Repository {
    string filename;
    map<string, T*> items;
    using FactoryFn = T*(*)(const string&);
    FactoryFn factory;
    Repository(const Repository&) = delete;
    Repository& operator=(const Repository&) = delete;

public:
    explicit Repository(const string& filename, FactoryFn factory = nullptr)
        : filename(filename), factory(factory) {}

    void save(T* item) {
        string key = item->getKey();
        auto it = items.find(key);
        if (it != items.end()) {
            delete it->second;
            items.erase(it);
        }
        items[key] = item;
        flushToFile();
    }

    vector<T*> load() {
        vector<T*> result;
        ifstream file(filename);
        if (!file.is_open()) return result;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            T* item = factory ? factory(line) : nullptr;
            if (item) {
                items[item->getKey()] = item;
                result.push_back(item);
            }
        }
        return result;
    }

    T* find(const string& key) const {
        auto it = items.find(key);
        if (it != items.end()) return it->second;
        return nullptr;
    }

    vector<T*> getAll() const {
        vector<T*> result;
        for (const auto& kv : items) result.push_back(kv.second);
        return result;
    }

    bool contains(const string& key) const {
        return items.find(key) != items.end();
    }

    void remove(const string& key) {
        auto it = items.find(key);
        if (it != items.end()) {
            delete it->second;
            items.erase(it);
            flushToFile();
        }
    }

    size_t size() const { return items.size(); }

    void flushToFile() {
        ofstream file(filename);
        if (!file.is_open()) return;
        for (const auto& kv : items) {
            file << kv.second->toCSV() << "\n";
        }
    }

    ~Repository() {
        for (auto& kv : items) {
            delete kv.second;
        }
        items.clear();
    }
};

