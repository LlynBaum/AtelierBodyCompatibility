#pragma once

#include <cstdint>
#include <filesystem>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace AtelierBodyCompat
{

enum class CompatStatus : int32_t
{
    Unknown = 0,
    Compatible = 1,
    Incompatible = 2,
};

enum class TfStatus : int32_t
{
    None = 0,
    Compatible = 1,
    Warning = 2,
    Unknown = 3,
};

struct ItemRecord
{
    uint64_t tweakId = 0;
    std::string tweakName;
    int32_t confidence = 3; // 1 = Tier1 (.archive/.app/.xl), 2 = Tier2 (YAML/filename), 3 = Tier3 (slot/fallback)
    bool isUniversal = false;
    bool isFeet = false;
    bool hasTfTag = false;
    bool hasNonTfTag = false;
    std::vector<std::string> supportedBodies; // canonical body IDs
    std::string supportedBodiesDisplay;
    std::string sourceInfo;
};

struct ArchiveCacheEntry
{
    std::string filename;
    int64_t mtimeTicks = 0;
    uint64_t fileSize = 0;
    std::vector<std::string> entityNames;
    std::vector<std::string> dynamicBodies;
    std::vector<std::string> textBodyTags;
    bool hasTfTag = false;
    bool hasNonTfTag = false;
};

struct ItemQueryResult
{
    CompatStatus status = CompatStatus::Unknown;
    int32_t confidence = 3;
    TfStatus tfStatus = TfStatus::None;
    bool isUniversal = false;
    std::string supportedBodies;
    std::string reason;
};

class CompatScanner
{
public:
    static CompatScanner& Get();

    void Initialize(const std::filesystem::path& gameDir);
    void Rescan();

    void SetBodyOverride(const std::string& bodyId);
    std::string GetActiveBodyId() const;
    std::string GetActiveBodyDisplayName() const;
    bool HasToggleableFeet() const;

    ItemQueryResult QueryItem(uint64_t tweakDbId) const;

    static std::string BodyIdToDisplayName(const std::string& bodyId);
    static uint64_t ComputeTweakDBID(const std::string& name);
    static uint64_t ComputeFnv1a64(const std::string& path);

private:
    CompatScanner() = default;

    void LoadCache(const std::filesystem::path& cachePath,
                   std::unordered_map<std::string, ArchiveCacheEntry>& outCache) const;
    void SaveCache(const std::filesystem::path& cachePath,
                   const std::unordered_map<std::string, ArchiveCacheEntry>& cache) const;

    ArchiveCacheEntry ScanArchiveFile(const std::filesystem::path& archPath) const;

    mutable std::shared_mutex m_mutex;
    std::filesystem::path m_gameDir;
    std::string m_detectedBodyId = "vanilla";
    std::string m_overrideBodyId = "auto";
    bool m_hasToggleableFeet = false;
    std::unordered_map<uint64_t, ItemRecord> m_items;
};

} // namespace AtelierBodyCompat
