#ifndef VISUAL_HASH_TABLE_HPP
#define VISUAL_HASH_TABLE_HPP

#include <cstddef>
#include <list>
#include <vector>

struct VisualInfo {
    float x{0.f};
    float y{0.f};
    float vx{0.f};
    float vy{0.f};
    float target_x{0.f};
    float target_y{0.f};
    float waypoint_x{0.f};
    float waypoint_y{0.f};
    bool moving{false};
    bool has_waypoint{false};
    bool remove_when_finished{false};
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
    void insertAnimated(
        int id,
        const VisualInfo& start,
        float target_x,
        float target_y,
        bool remove_when_finished = false);
    void insertAnimatedVia(
        int id,
        const VisualInfo& start,
        float waypoint_x,
        float waypoint_y,
        float target_x,
        float target_y,
        bool remove_when_finished = false);
    VisualInfo* find(int id);
    const VisualInfo* find(int id) const;
    bool remove(int id);
    const std::vector<std::list<HashEntry>>& getBuckets() const;
    void clear();
    void advanceAnimations();
    void snapAnimations();
};

#endif // VISUAL_HASH_TABLE_HPP