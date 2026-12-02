#include "hashtable.hpp"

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


VisualInfo* VisualHashTable::find(int id) {
    int index = hash(id);

    for (auto& entry : buckets[index]) {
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
