#ifndef VISUAL_HASH_TABLE_HPP
#define VISUAL_HASH_TABLE_HPP

#include <cstddef>
#include <list>
#include <vector>

struct VisualInfo {
    int x;
    int y;

    int vx;  // velocity in x
    int vy;  // velocity in y
};

class VisualHashTable {
private:
    struct HashEntry {
        int id;
        VisualInfo info;
    };

    std::vector<std::list<HashEntry>> buckets;

    int hash(int id) const;

public:
    explicit VisualHashTable(int size = 101);

    void insert(int id, const VisualInfo& info);
    VisualInfo* find(int id);
    bool remove(int id);
    const std::vector<std::list<HashEntry>>& getBuckets() const;
    void clear();
};

#endif // VISUAL_HASH_TABLE_HPP