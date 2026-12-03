#include "hashtable.hpp"

#include <cmath>

namespace {
constexpr float animation_speed = 2.f;

bool setVelocity(VisualInfo& info, const float target_x, const float target_y) {
    const float dx = target_x - info.x;
    const float dy = target_y - info.y;
    const float distance = std::hypot(dx, dy);
    if (distance == 0.f) {
        info.vx = 0.f;
        info.vy = 0.f;
        info.moving = false;
        return false;
    }

    info.vx = dx / distance * animation_speed;
    info.vy = dy / distance * animation_speed;
    info.moving = true;
    return true;
}
}

VisualHashTable::VisualHashTable(int size)
    : buckets(size > 0 ? static_cast<std::size_t>(size) : 1) {}

int VisualHashTable::hash(int id) const {
    const auto bucketCount = buckets.size();
    const auto unsignedId = static_cast<std::size_t>(id);
    return static_cast<int>(unsignedId % bucketCount);
}

void VisualHashTable::insert(int id, const VisualInfo& info) {
    int index = hash(id);

    for (auto& entry : buckets[index]) {
        if (entry.id == id) {
            entry.info = info;
            return;
        }
    }

    buckets[index].push_back({id, info});
}

void VisualHashTable::insertAnimated(
    const int id,
    const VisualInfo& start,
    const float target_x,
    const float target_y,
    const bool remove_when_finished)
{
    VisualInfo info{start.x, start.y};
    info.target_x = target_x;
    info.target_y = target_y;
    info.remove_when_finished = remove_when_finished;
    if (!setVelocity(info, target_x, target_y)) {
        if (remove_when_finished) {
            remove(id);
            return;
        }
    }

    insert(id, info);
}

void VisualHashTable::insertAnimatedVia(
    const int id,
    const VisualInfo& start,
    const float waypoint_x,
    const float waypoint_y,
    const float target_x,
    const float target_y,
    const bool remove_when_finished)
{
    VisualInfo info{start.x, start.y};
    info.target_x = target_x;
    info.target_y = target_y;
    info.waypoint_x = waypoint_x;
    info.waypoint_y = waypoint_y;
    info.has_waypoint = true;
    info.remove_when_finished = remove_when_finished;

    if (!setVelocity(info, waypoint_x, waypoint_y)) {
        info.has_waypoint = false;
        if (!setVelocity(info, target_x, target_y) && remove_when_finished) {
            remove(id);
            return;
        }
    }

    insert(id, info);
}


VisualInfo* VisualHashTable::find(int id) {
    int index = hash(id);

    for (auto& entry : buckets[index]) {
        if (entry.id == id) {
            return &entry.info;
        }
    }

    return nullptr;
}

const VisualInfo* VisualHashTable::find(const int id) const {
    const int index = hash(id);

    for (const auto& entry : buckets[index]) {
        if (entry.id == id) {
            return &entry.info;
        }
    }

    return nullptr;
}


bool VisualHashTable::remove(int id) {
    int index = hash(id);

    for (auto it = buckets[index].begin();
         it != buckets[index].end();
         ++it)
    {
        if (it->id == id) {
            buckets[index].erase(it);
            return true;
        }
    }

    return false;
}

const std::vector<std::list<VisualHashTable::HashEntry>>&
VisualHashTable::getBuckets() const {
    return buckets;
}

void VisualHashTable::clear() {
    for (auto& bucket : buckets) {
        bucket.clear();
    }

}

void VisualHashTable::advanceAnimations() {
    for (auto& bucket : buckets) {
        auto entry = bucket.begin();
        while (entry != bucket.end()) {
            VisualInfo& info = entry->info;
            if (!info.moving) {
                ++entry;
                continue;
            }

            const float destination_x = info.has_waypoint ? info.waypoint_x : info.target_x;
            const float destination_y = info.has_waypoint ? info.waypoint_y : info.target_y;
            if (std::hypot(destination_x - info.x, destination_y - info.y) <= animation_speed) {
                info.x = destination_x;
                info.y = destination_y;
                info.vx = 0.f;
                info.vy = 0.f;
                if (info.has_waypoint) {
                    info.has_waypoint = false;
                    if (setVelocity(info, info.target_x, info.target_y)) {
                        ++entry;
                        continue;
                    }
                }

                info.moving = false;
                if (info.remove_when_finished) {
                    entry = bucket.erase(entry);
                    continue;
                }
                ++entry;
                continue;
            }

            info.x += info.vx;
            info.y += info.vy;
            ++entry;
        }
    }
}

void VisualHashTable::snapAnimations() {
    for (auto& bucket : buckets) {
        auto entry = bucket.begin();
        while (entry != bucket.end()) {
            VisualInfo& info = entry->info;
            if (!info.moving) {
                ++entry;
                continue;
            }

            info.x = info.target_x;
            info.y = info.target_y;
            info.vx = 0.f;
            info.vy = 0.f;
            info.moving = false;
            info.has_waypoint = false;
            if (info.remove_when_finished) {
                entry = bucket.erase(entry);
            } else {
                ++entry;
            }
        }
    }
}
