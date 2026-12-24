// Copyright (C) 2026 Cyberalien. AGPL-3.0-or-later.
#pragma once
#include <atomic>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>

namespace cyinsights {
// Disposable directory holding what one opened capture was decoded into. All
// of it can be rebuilt from the original file, so it is removed as soon as the
// document and every reader sharing it are gone.
class CaptureCache {
public:
    // The directory itself is created by its first writer; extraction requires
    // a path that does not exist yet.
    static std::shared_ptr<CaptureCache> Create(const std::string& prefix={},const std::filesystem::path& root=Root());
    ~CaptureCache();
    CaptureCache(const CaptureCache&)=delete;
    CaptureCache& operator=(const CaptureCache&)=delete;
    const std::filesystem::path& Path() const {return path_;}
    static std::filesystem::path Root();
    static std::string NewName(const std::string& prefix={});
    // Removes caches whose owning process no longer runs (crash, power loss or
    // versions that never cleaned up). Unrecognized names are left untouched.
    static unsigned RemoveAbandoned(const std::filesystem::path& root=Root(),const std::atomic<bool>* cancel=nullptr);
private:
    explicit CaptureCache(std::filesystem::path path):path_(std::move(path)){}
    std::filesystem::path path_;
};
// Shares a file-backed reader together with its cache: background work holding
// the reader keeps its files, and the reader closes them before removal.
template<class T> std::shared_ptr<T> KeepCache(std::shared_ptr<T> reader,std::shared_ptr<CaptureCache> cache) {
    if(!reader||!cache)return reader;
    auto* address=reader.get();
    return std::shared_ptr<T>(address,[reader=std::move(reader),cache=std::move(cache)](T*) mutable {reader.reset();cache.reset();});
}
}
