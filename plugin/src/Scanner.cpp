#include "Scanner.hpp"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fstream>
#include <regex>
#include <sstream>

namespace AtelierBodyCompat
{

namespace
{

using OodleDecompressFn = int64_t(__stdcall*)(const void* compBuf, int64_t compBufSize, void* rawBuf, int64_t rawLen,
                                              int32_t fuzzSafe, int32_t checkCRC, int32_t verbosity, void* decBufBase,
                                              int64_t decBufSize, void* fpCallback, void* callbackUserData,
                                              void* decoderMemory, int64_t decoderMemorySize, int32_t threadPhase);

OodleDecompressFn g_oodleDecompress = nullptr;

bool EnsureOodleLoaded(const std::filesystem::path& gameDir)
{
    if (g_oodleDecompress)
        return true;

    HMODULE hMod = GetModuleHandleW(L"oo2ext_7_win64.dll");
    if (!hMod && !gameDir.empty())
    {
        auto dllPath = gameDir / L"bin" / L"x64" / L"oo2ext_7_win64.dll";
        hMod = LoadLibraryW(dllPath.c_str());
    }
    if (!hMod)
        return false;

    g_oodleDecompress = reinterpret_cast<OodleDecompressFn>(GetProcAddress(hMod, "OodleLZ_Decompress"));
    return g_oodleDecompress != nullptr;
}

bool DecompressKark(const uint8_t* raw, size_t rawSize, std::vector<uint8_t>& out)
{
    if (!g_oodleDecompress || rawSize < 8 || std::memcmp(raw, "KARK", 4) != 0)
        return false;

    uint32_t uncompSize = 0;
    std::memcpy(&uncompSize, raw + 4, 4);
    if (uncompSize == 0 || uncompSize > 16u * 1024u * 1024u)
        return false;

    out.resize(uncompSize);
    int64_t res = g_oodleDecompress(raw + 8, static_cast<int64_t>(rawSize - 8), out.data(),
                                    static_cast<int64_t>(uncompSize), 0, 0, 0, nullptr, 0, nullptr, nullptr, nullptr, 0,
                                    3);
    if (res <= 0)
    {
        out.clear();
        return false;
    }
    out.resize(static_cast<size_t>(res));
    return true;
}

std::string ToLower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string Trim(const std::string& s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
        ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
        --end;
    return s.substr(start, end - start);
}

std::string StripQuotes(std::string s)
{
    s = Trim(s);
    if (s.size() >= 2 && ((s.front() == '"' && s.back() == '"') || (s.front() == '\'' && s.back() == '\'')))
        return s.substr(1, s.size() - 2);
    return s;
}

bool ContainsAny(const std::string& haystackLower, std::initializer_list<const char*> needles)
{
    for (const char* n : needles)
    {
        if (haystackLower.find(n) != std::string::npos)
            return true;
    }
    return false;
}

const std::vector<std::pair<std::string, std::string>>& BodyDisplayList()
{
    static const std::vector<std::pair<std::string, std::string>> list = {
        {"vanilla", "Vanilla / VTK"}, {"ebb", "Hyst EBB"},   {"ebbp", "Hyst EBBP"},   {"ebbrb", "Hyst EBBRB"},
        {"ebbprb", "Hyst EBBPRB"},    {"rb", "Hyst RB"},     {"angel", "Hyst Angel"}, {"lush", "Lush"},
        {"solo", "Solo"},             {"eve", "EVE"},        {"flat", "Flat"},        {"gymfiend", "Gymfiend"},
        {"adonis", "Adonis"},         {"atlas", "Atlas"},
    };
    return list;
}

int BodyOrderIndex(const std::string& bodyId)
{
    const auto& list = BodyDisplayList();
    for (size_t i = 0; i < list.size(); ++i)
    {
        if (list[i].first == bodyId)
            return static_cast<int>(i);
    }
    return 99;
}

std::string FormatBodyList(const std::vector<std::string>& bodies)
{
    std::string out;
    for (size_t i = 0; i < bodies.size(); ++i)
    {
        if (i > 0)
            out += ", ";
        out += CompatScanner::BodyIdToDisplayName(bodies[i]);
    }
    return out;
}

struct BodyPattern
{
    const char* bodyId;
    std::regex re;
};

const std::vector<BodyPattern>& GetBodyTokenPatterns()
{
    static const std::string sep = R"((?:^|[\s_\-./\\!{}\[\]()+]))";
    static const std::string end = R"((?:$|[\s_\-./\\!{}\[\]()+]))";
    static const std::vector<BodyPattern> patterns = {
        {"ebbprb", std::regex(sep + R"((?:ebbprb|ebbp[\-_]?rb|ebb[\-_]?p[\-_]?rb))" + end, std::regex::icase)},
        {"ebbrb", std::regex(sep + R"((?:ebbrb|ebb[\-_]?rb))" + end, std::regex::icase)},
        {"ebbp", std::regex(sep + R"((?:ebbp|ebb[\-_]?p|ebb[\-_]?pushup))" + end, std::regex::icase)},
        {"ebb", std::regex(sep + R"((?:ebb|enhanced[\-_]?big[\-_]?breasts?))" + end, std::regex::icase)},
        {"angel", std::regex(sep + R"((?:angel|angel[\-_]?body))" + end, std::regex::icase)},
        {"rb", std::regex(sep + R"((?:rb|realistic[\-_]?butt|hyst[\-_]?rb))" + end, std::regex::icase)},
        {"lush", std::regex(sep + R"((?:lush|lush[\-_]?body))" + end, std::regex::icase)},
        {"solo", std::regex(sep + R"((?:solo|solo[\-_]?body|solo[\-_]?og|solo[\-_]?ult(?:imate)?|solo2))" + end,
                            std::regex::icase)},
        {"eve", std::regex(sep + R"((?:eve|eve[\-_]?body|vtk[\-_]?eve))" + end, std::regex::icase)},
        {"flat", std::regex(sep + R"((?:flat|flat[\-_]?chest|small[\-_]?boobs?))" + end, std::regex::icase)},
        {"vanilla", std::regex(sep + R"((?:vanilla|vtk|vtk[\-_]?vanilla|base[\-_]?body|default[\-_]?body))" + end,
                               std::regex::icase)},
        {"gymfiend", std::regex(sep + R"((?:gymfiend|gym[\-_]?fiend))" + end, std::regex::icase)},
        {"adonis", std::regex(sep + R"((?:adonis))" + end, std::regex::icase)},
        {"atlas", std::regex(sep + R"((?:atlas[\-_]?body|atlas))" + end, std::regex::icase)},
    };
    return patterns;
}

const std::vector<BodyPattern>& GetActiveBodyArchivePatterns()
{
    static const std::vector<BodyPattern> patterns = {
        {"angel", std::regex(R"((?:hyst.*angel|angel.*body|body.*angel))", std::regex::icase)},
        {"ebbprb",
         std::regex(R"((?:ebbprb|ebbp[\-_]?rb).*body|body.*(?:ebbprb|ebbp[\-_]?rb)|hyst.*(?:ebbprb|ebbp[\-_]?rb))",
                    std::regex::icase)},
        {"ebbrb",
         std::regex(R"((?:ebbrb|ebb[\-_]?rb).*body|body.*(?:ebbrb|ebb[\-_]?rb)|hyst.*(?:ebbrb|ebb[\-_]?rb))",
                    std::regex::icase)},
        {"ebbp",
         std::regex(R"((?:ebbp|ebb[\-_]?pushup).*body|body.*(?:ebbp|ebb[\-_]?pushup)|hyst.*ebbp)", std::regex::icase)},
        {"ebb",
         std::regex(R"((?:^|[_\-\s])ebb(?:[_\-\s]|$).*body|body.*(?:^|[_\-\s])ebb(?:[_\-\s]|$)|hyst.*(?:^|[_\-\s])ebb(?:[_\-\s]|$))",
                    std::regex::icase)},
        {"rb", std::regex(R"((?:hyst.*realistic|realistic[\-_]?butt|hyst[\-_]?rb.*body))", std::regex::icase)},
        {"lush", std::regex(R"((?:lush.*body|body.*lush))", std::regex::icase)},
        {"solo", std::regex(R"((?:solo.*body|body.*solo|solo[\-_]?ultimate))", std::regex::icase)},
        {"eve", std::regex(R"((?:eve.*body|body.*eve|vtk[\-_]?eve))", std::regex::icase)},
        {"flat", std::regex(R"((?:flat[\-_]?chest.*body|vtk.*flat))", std::regex::icase)},
        {"gymfiend", std::regex(R"((?:gymfiend))", std::regex::icase)},
        {"adonis", std::regex(R"((?:adonis.*body|body.*adonis))", std::regex::icase)},
        {"vanilla",
         std::regex(R"((?:vtk[\-_]?vanillahd|xbaebsae[\-_]?vanilla|vtk[\-_]?femv[\-_]?vanilla|vanilla[\-_]?hd[\-_]?body))",
                    std::regex::icase)},
    };
    return patterns;
}

void ExtractBodyTagsFromString(const std::string& raw, std::unordered_set<std::string>& outTags)
{
    if (raw.empty())
        return;
    std::string low = ToLower(raw);
    if (ContainsAny(low, {"atlas_inventory", "inkatlas", "template.xbm", "icon", "van_0", "vehicle"}))
        return;

    std::string masked = low;
    for (const auto& pat : GetBodyTokenPatterns())
    {
        if (std::regex_search(masked, pat.re))
        {
            outTags.insert(pat.bodyId);
            masked = std::regex_replace(masked, pat.re, " ");
        }
    }
}

void CheckTfTagsInString(const std::string& raw, bool& hasTf, bool& hasNonTf)
{
    static const std::string sep = R"((?:^|[\s_\-./\\!{}\[\]()+]))";
    static const std::string end = R"((?:$|[\s_\-./\\!{}\[\]()+]))";
    static const std::regex tfNeg(sep + R"((?:non[\-_]?tf|notf|no[\-_]?tf|flat[\-_]?feet))" + end, std::regex::icase);
    static const std::regex tfPos(sep + R"((?:tf|toggleable[\-_]?feet|switch[\-_]?feet|high[\-_]?heels?|heels?))" + end,
                                  std::regex::icase);

    if (std::regex_search(raw, tfNeg))
        hasNonTf = true;
    else if (std::regex_search(raw, tfPos))
        hasTf = true;
}

bool ExtractCr2wStrings(const std::vector<uint8_t>& data, std::string& outType, std::vector<std::string>& outStrings)
{
    if (data.size() < 52 || std::memcmp(data.data(), "CR2W", 4) != 0)
        return false;

    uint32_t strOff = 0, strSz = 0;
    std::memcpy(&strOff, data.data() + 40, 4);
    std::memcpy(&strSz, data.data() + 44, 4);
    if (strOff == 0 || strSz == 0 || static_cast<size_t>(strOff) + strSz > data.size())
        return false;

    outType.clear();
    outStrings.clear();

    const char* p = reinterpret_cast<const char*>(data.data() + strOff);
    size_t i = 0;
    while (i < strSz)
    {
        size_t start = i;
        while (i < strSz && p[i] != '\0')
            ++i;
        if (i > start)
        {
            std::string s(p + start, i - start);
            if (outType.empty())
            {
                if (s == "appearanceAppearanceResource" || s == "entEntityTemplate" || s == "C2dArray")
                    outType = s;
            }
            outStrings.push_back(std::move(s));
        }
        ++i;
    }
    return !outStrings.empty();
}

void ExtractAsciiRuns(const std::vector<uint8_t>& data, std::vector<std::string>& outStrings)
{
    size_t i = 0;
    while (i < data.size())
    {
        if (data[i] >= 0x20 && data[i] <= 0x7E)
        {
            size_t start = i;
            while (i < data.size() && data[i] >= 0x20 && data[i] <= 0x7E && (i - start) < 240)
                ++i;
            if (i - start >= 4)
            {
                outStrings.emplace_back(reinterpret_cast<const char*>(data.data() + start), i - start);
            }
        }
        else
        {
            ++i;
        }
    }
}

void ExtractMeshPathsFromString(const std::string& s, std::unordered_set<std::string>& seen,
                                std::vector<std::string>& outMeshes)
{
    static const std::regex meshRe(R"(\*?[A-Za-z0-9_.\-\\/{}]+\.mesh)", std::regex::icase);
    auto begin = std::sregex_iterator(s.begin(), s.end(), meshRe);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it)
    {
        std::string m = it->str();
        if (seen.insert(m).second)
            outMeshes.push_back(std::move(m));
    }
}

std::string ReplaceCaseInsensitive(std::string str, const std::string& fromLower, const std::string& to)
{
    std::string low = ToLower(str);
    size_t pos = 0;
    while ((pos = low.find(fromLower, pos)) != std::string::npos)
    {
        str.replace(pos, fromLower.size(), to);
        low.replace(pos, fromLower.size(), to);
        pos += to.size();
    }
    return str;
}

void ResolveDynamicBodyTemplates(const std::vector<std::string>& meshPaths,
                                 const std::unordered_set<uint64_t>& recordHashes,
                                 std::vector<std::string>& outBodies)
{
    static const std::vector<std::pair<const char*, const char*>> probes = {
        {"base_body", "vanilla"}, {"vanilla", "vanilla"}, {"vtk", "vanilla"},     {"ebb", "ebb"},
        {"ebbp", "ebbp"},         {"ebb_p", "ebbp"},      {"pushup", "ebbp"},     {"ebbrb", "ebbrb"},
        {"ebb_rb", "ebbrb"},      {"ebbprb", "ebbprb"},   {"ebbp_rb", "ebbprb"},  {"rb", "rb"},
        {"angel", "angel"},       {"lush", "lush"},       {"solo", "solo"},       {"solo_og", "solo"},
        {"solo_ult", "solo"},     {"solo_ultimate", "solo"}, {"solo2", "solo"},   {"eve", "eve"},
        {"eve_body", "eve"},      {"vtk_eve", "eve"},        {"flat", "flat"},
        {"small", "flat"},        {"gymfiend", "gymfiend"}, {"gym_fiend", "gymfiend"},
        {"adonis", "adonis"},     {"atlas", "atlas"},
    };
    static const std::array<const char*, 6> genders = {"w", "m", "wa", "ma", "pwa", "pma"};

    std::unordered_set<std::string> seen;
    for (const auto& rawPath : meshPaths)
    {
        std::string low = ToLower(rawPath);
        if (low.find("{body}") == std::string::npos)
            continue;

        std::string tmpl = rawPath;
        if (!tmpl.empty() && tmpl[0] == '*')
            tmpl.erase(tmpl.begin());
        std::replace(tmpl.begin(), tmpl.end(), '/', '\\');

        bool hasGender = (low.find("{gender}") != std::string::npos);
        size_t genderCount = hasGender ? genders.size() : 1;

        for (size_t gi = 0; gi < genderCount; ++gi)
        {
            std::string gTmpl = hasGender ? ReplaceCaseInsensitive(tmpl, "{gender}", genders[gi]) : tmpl;
            for (const auto& [probeToken, canonicalBody] : probes)
            {
                if (seen.count(canonicalBody))
                    continue;
                std::string candidate = ReplaceCaseInsensitive(gTmpl, "{body}", probeToken);
                if (recordHashes.count(CompatScanner::ComputeFnv1a64(candidate)))
                {
                    seen.insert(canonicalBody);
                    outBodies.push_back(canonicalBody);
                }
            }
        }
    }
}

struct YamlItemDef
{
    std::string tweakId;
    std::string baseRecord;
    std::vector<std::string> placementSlots;
    std::string appearanceName;
    std::string entityName;
    std::string sourceYaml;
};

std::string ExpandTemplate(std::string tmpl, const std::vector<std::pair<std::string, std::string>>& vars)
{
    for (const auto& [k, v] : vars)
    {
        std::string needle = "${" + k + "}";
        size_t pos = 0;
        while ((pos = tmpl.find(needle, pos)) != std::string::npos)
        {
            tmpl.replace(pos, needle.size(), v);
            pos += v.size();
        }
    }
    return tmpl;
}

void ParseTweakYaml(const std::filesystem::path& yamlPath, std::vector<YamlItemDef>& outItems)
{
    std::ifstream in(yamlPath);
    if (!in.is_open())
        return;

    std::string yamlName = yamlPath.filename().string();
    std::string currentKey;
    std::string baseRec;
    std::vector<std::string> slots;
    std::string appearance;
    std::string entity;
    std::vector<std::vector<std::pair<std::string, std::string>>> instances;
    int section = 0; // 0 = none, 1 = instances, 2 = slots

    auto flush = [&]() {
        if (currentKey.rfind("Items.", 0) != 0)
            return;
        if (!instances.empty())
        {
            for (const auto& inst : instances)
            {
                YamlItemDef def;
                def.tweakId = ExpandTemplate(currentKey, inst);
                def.baseRecord = baseRec;
                def.placementSlots = slots;
                def.appearanceName = ExpandTemplate(appearance, inst);
                def.entityName = ExpandTemplate(entity, inst);
                def.sourceYaml = yamlName;
                outItems.push_back(std::move(def));
            }
        }
        else if (currentKey.find("${") == std::string::npos)
        {
            YamlItemDef def;
            def.tweakId = currentKey;
            def.baseRecord = baseRec;
            def.placementSlots = slots;
            def.appearanceName = appearance;
            def.entityName = entity;
            def.sourceYaml = yamlName;
            outItems.push_back(std::move(def));
        }
    };

    std::string rawLine;
    while (std::getline(in, rawLine))
    {
        auto hashPos = rawLine.find('#');
        if (hashPos != std::string::npos)
            rawLine.resize(hashPos);
        while (!rawLine.empty() && (rawLine.back() == '\r' || rawLine.back() == ' ' || rawLine.back() == '\t'))
            rawLine.pop_back();
        if (rawLine.empty())
            continue;

        bool indented = (rawLine[0] == ' ' || rawLine[0] == '\t');
        if (!indented && rawLine.back() == ':')
        {
            flush();
            currentKey = Trim(rawLine.substr(0, rawLine.size() - 1));
            baseRec.clear();
            slots.clear();
            appearance.clear();
            entity.clear();
            instances.clear();
            section = 0;
            continue;
        }

        if (currentKey.empty())
            continue;

        std::string trimmed = Trim(rawLine);
        if (trimmed == "$instances:")
        {
            section = 1;
            continue;
        }
        if (trimmed == "placementSlots:")
        {
            section = 2;
            continue;
        }

        if (section == 1 && !trimmed.empty() && trimmed[0] == '-')
        {
            auto lbrace = trimmed.find('{');
            auto rbrace = trimmed.rfind('}');
            if (lbrace != std::string::npos && rbrace != std::string::npos && rbrace > lbrace)
            {
                std::string inner = trimmed.substr(lbrace + 1, rbrace - lbrace - 1);
                std::vector<std::pair<std::string, std::string>> pairs;
                std::stringstream ss(inner);
                std::string item;
                while (std::getline(ss, item, ','))
                {
                    auto colon = item.find(':');
                    if (colon != std::string::npos)
                    {
                        pairs.emplace_back(Trim(item.substr(0, colon)), StripQuotes(item.substr(colon + 1)));
                    }
                }
                if (!pairs.empty())
                    instances.push_back(std::move(pairs));
            }
            continue;
        }

        if (section == 2 && !trimmed.empty() && trimmed[0] == '-')
        {
            std::string val = Trim(trimmed.substr(1));
            if (val.rfind("!append-once", 0) == 0)
                val = Trim(val.substr(12));
            else if (val.rfind("!append", 0) == 0)
                val = Trim(val.substr(7));
            if (!val.empty())
                slots.push_back(val);
            continue;
        }

        auto colon = trimmed.find(':');
        if (colon != std::string::npos)
        {
            section = 0;
            std::string k = Trim(trimmed.substr(0, colon));
            std::string v = StripQuotes(trimmed.substr(colon + 1));
            if (k == "$base")
                baseRec = v;
            else if (k == "appearanceName")
                appearance = v;
            else if (k == "entityName")
                entity = v;
        }
    }
    flush();
}

std::string JoinPipe(const std::vector<std::string>& v)
{
    std::string out;
    for (size_t i = 0; i < v.size(); ++i)
    {
        if (i > 0)
            out.push_back('|');
        out += v[i];
    }
    return out;
}

std::vector<std::string> SplitPipe(const std::string& s)
{
    std::vector<std::string> out;
    if (s.empty())
        return out;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, '|'))
    {
        if (!tok.empty())
            out.push_back(tok);
    }
    return out;
}

} // namespace

CompatScanner& CompatScanner::Get()
{
    static CompatScanner instance;
    return instance;
}

std::string CompatScanner::BodyIdToDisplayName(const std::string& bodyId)
{
    for (const auto& [id, disp] : BodyDisplayList())
    {
        if (id == bodyId)
            return disp;
    }
    return bodyId;
}

uint64_t CompatScanner::ComputeTweakDBID(const std::string& name)
{
    // Standard IEEE 802.3 CRC32 (matches Cyberpunk 2077 RED4ext::TweakDBID)
    static std::array<uint32_t, 256> table = []() {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; ++i)
        {
            uint32_t c = i;
            for (int j = 0; j < 8; ++j)
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            t[i] = c;
        }
        return t;
    }();

    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char c : name)
        crc = table[(crc ^ c) & 0xFFu] ^ (crc >> 8);
    crc ^= 0xFFFFFFFFu;

    uint64_t len = static_cast<uint64_t>(name.size()) & 0xFFull;
    return static_cast<uint64_t>(crc) | (len << 32);
}

uint64_t CompatScanner::ComputeFnv1a64(const std::string& path)
{
    uint64_t h = 0xCBF29CE484222325ull;
    for (unsigned char c : path)
    {
        unsigned char lc = static_cast<unsigned char>(std::tolower(c));
        if (lc == '/')
            lc = '\\';
        h ^= lc;
        h *= 0x100000001B3ull;
    }
    return h;
}

void CompatScanner::Initialize(const std::filesystem::path& gameDir)
{
    {
        std::unique_lock lock(m_mutex);
        m_gameDir = gameDir;
    }
    Rescan();
}

void CompatScanner::SetBodyOverride(const std::string& bodyId)
{
    std::string low = ToLower(bodyId);
    if (low.empty())
        low = "auto";
    std::unique_lock lock(m_mutex);
    m_overrideBodyId = low;
}

std::string CompatScanner::GetActiveBodyId() const
{
    std::shared_lock lock(m_mutex);
    if (!m_overrideBodyId.empty() && m_overrideBodyId != "auto")
        return m_overrideBodyId;
    return m_detectedBodyId;
}

std::string CompatScanner::GetActiveBodyDisplayName() const
{
    return BodyIdToDisplayName(GetActiveBodyId());
}

bool CompatScanner::HasToggleableFeet() const
{
    std::shared_lock lock(m_mutex);
    return m_hasToggleableFeet;
}

void CompatScanner::LoadCache(const std::filesystem::path& cachePath,
                              std::unordered_map<std::string, ArchiveCacheEntry>& outCache) const
{
    std::ifstream in(cachePath);
    if (!in.is_open())
        return;

    std::string header;
    if (!std::getline(in, header) || header != "ABC_CACHE_V2")
        return;

    std::string line;
    while (std::getline(in, line))
    {
        std::stringstream ss(line);
        std::string key, fname, mtimeStr, sizeStr, tfStr, nonTfStr, ents, dynB, txtB;
        if (!std::getline(ss, key, '\t')) continue;
        if (!std::getline(ss, fname, '\t')) continue;
        if (!std::getline(ss, mtimeStr, '\t')) continue;
        if (!std::getline(ss, sizeStr, '\t')) continue;
        if (!std::getline(ss, tfStr, '\t')) continue;
        if (!std::getline(ss, nonTfStr, '\t')) continue;
        std::getline(ss, ents, '\t');
        std::getline(ss, dynB, '\t');
        std::getline(ss, txtB, '\t');

        ArchiveCacheEntry e;
        e.filename = fname;
        try
        {
            e.mtimeTicks = std::stoll(mtimeStr);
            e.fileSize = std::stoull(sizeStr);
        }
        catch (...)
        {
            continue;
        }
        e.hasTfTag = (tfStr == "1");
        e.hasNonTfTag = (nonTfStr == "1");
        e.entityNames = SplitPipe(ents);
        e.dynamicBodies = SplitPipe(dynB);
        e.textBodyTags = SplitPipe(txtB);
        outCache[key] = std::move(e);
    }
}

void CompatScanner::SaveCache(const std::filesystem::path& cachePath,
                              const std::unordered_map<std::string, ArchiveCacheEntry>& cache) const
{
    std::error_code ec;
    std::filesystem::create_directories(cachePath.parent_path(), ec);
    std::ofstream out(cachePath, std::ios::trunc);
    if (!out.is_open())
        return;

    out << "ABC_CACHE_V2\n";
    for (const auto& [key, e] : cache)
    {
        out << key << '\t' << e.filename << '\t' << e.mtimeTicks << '\t' << e.fileSize << '\t'
            << (e.hasTfTag ? "1" : "0") << '\t' << (e.hasNonTfTag ? "1" : "0") << '\t' << JoinPipe(e.entityNames)
            << '\t' << JoinPipe(e.dynamicBodies) << '\t' << JoinPipe(e.textBodyTags) << '\n';
    }
}

ArchiveCacheEntry CompatScanner::ScanArchiveFile(const std::filesystem::path& archPath) const
{
    ArchiveCacheEntry entry;
    entry.filename = archPath.filename().string();

    std::error_code ec;
    entry.fileSize = std::filesystem::file_size(archPath, ec);
    auto ftime = std::filesystem::last_write_time(archPath, ec);
    entry.mtimeTicks = ftime.time_since_epoch().count();

    std::ifstream f(archPath, std::ios::binary);
    if (!f.is_open())
        return entry;

    uint8_t hdr[40];
    f.read(reinterpret_cast<char*>(hdr), 40);
    if (f.gcount() < 40 || std::memcmp(hdr, "RDAR", 4) != 0)
        return entry;

    uint64_t idxOff = 0;
    std::memcpy(&idxOff, hdr + 8, 8);
    if (idxOff >= entry.fileSize)
        return entry;

    f.seekg(static_cast<std::streamoff>(idxOff));
    uint8_t tblHdr[28];
    f.read(reinterpret_cast<char*>(tblHdr), 28);
    if (f.gcount() < 28)
        return entry;

    uint32_t recCnt = 0, segCnt = 0;
    std::memcpy(&recCnt, tblHdr + 16, 4);
    std::memcpy(&segCnt, tblHdr + 20, 4);
    if (recCnt > 200000 || segCnt > 500000)
        return entry;

    struct RdarRec
    {
        uint64_t hash;
        uint32_t s0;
        uint32_t s1;
    };
    struct RdarSeg
    {
        uint64_t off;
        uint32_t zsz;
        uint32_t sz;
    };

    std::vector<RdarRec> records(recCnt);
    std::unordered_set<uint64_t> recordHashes;
    recordHashes.reserve(recCnt);

    std::vector<uint8_t> recBuf(static_cast<size_t>(recCnt) * 56);
    f.read(reinterpret_cast<char*>(recBuf.data()), static_cast<std::streamsize>(recBuf.size()));
    if (static_cast<size_t>(f.gcount()) < recBuf.size())
        return entry;

    for (uint32_t i = 0; i < recCnt; ++i)
    {
        const uint8_t* p = recBuf.data() + static_cast<size_t>(i) * 56;
        std::memcpy(&records[i].hash, p, 8);
        std::memcpy(&records[i].s0, p + 20, 4);
        std::memcpy(&records[i].s1, p + 24, 4);
        recordHashes.insert(records[i].hash);
    }

    std::vector<RdarSeg> segments(segCnt);
    std::vector<uint8_t> segBuf(static_cast<size_t>(segCnt) * 16);
    f.read(reinterpret_cast<char*>(segBuf.data()), static_cast<std::streamsize>(segBuf.size()));
    if (static_cast<size_t>(f.gcount()) < segBuf.size())
        return entry;

    for (uint32_t i = 0; i < segCnt; ++i)
    {
        const uint8_t* p = segBuf.data() + static_cast<size_t>(i) * 16;
        std::memcpy(&segments[i].off, p, 8);
        std::memcpy(&segments[i].zsz, p + 8, 4);
        std::memcpy(&segments[i].sz, p + 12, 4);
    }

    std::unordered_set<std::string> seenEntities;
    std::unordered_set<std::string> seenMeshes;
    std::unordered_set<std::string> textBodyTags;
    std::vector<std::string> meshPaths;

    std::vector<uint8_t> rawBuf;
    std::vector<uint8_t> dataBuf;
    std::vector<std::string> strings;

    auto readSegment = [&](const RdarSeg& seg, std::vector<uint8_t>& out) -> bool {
        if (seg.sz == 0 || seg.sz > 256u * 1024u || seg.off + seg.zsz > entry.fileSize)
            return false;
        rawBuf.resize(seg.zsz);
        f.seekg(static_cast<std::streamoff>(seg.off));
        f.read(reinterpret_cast<char*>(rawBuf.data()), static_cast<std::streamsize>(seg.zsz));
        if (static_cast<size_t>(f.gcount()) < seg.zsz)
            return false;
        if (seg.zsz == seg.sz)
        {
            out = rawBuf;
            return true;
        }
        return DecompressKark(rawBuf.data(), rawBuf.size(), out);
    };

    for (const auto& rec : records)
    {
        if (rec.s0 >= segCnt)
            continue;
        if (!readSegment(segments[rec.s0], dataBuf))
            continue;

        std::string rtype;
        if (!ExtractCr2wStrings(dataBuf, rtype, strings))
            continue;

        for (const auto& s : strings)
        {
            if (s.find(".mesh") != std::string::npos || s.find(".MESH") != std::string::npos)
                ExtractMeshPathsFromString(s, seenMeshes, meshPaths);
        }

        if (rtype == "C2dArray")
        {
            std::vector<std::string> payloadToks;
            ExtractAsciiRuns(dataBuf, payloadToks);
            for (const auto& tok : payloadToks)
            {
                if (tok.find('\\') == std::string::npos && tok.find('/') == std::string::npos && tok != "CR2W" &&
                    tok != "C2dArray" && tok != "compiledData" && tok != "data" && tok != "None" &&
                    tok != "cookingPlatform" && tok != "ECookingPlatform" && tok != "PLATFORM_PC" &&
                    tok != "headers" && tok != "array:String" && tok != "name" && tok != "path" && tok != "preload" &&
                    tok != "true" && tok != "false")
                {
                    if (seenEntities.insert(tok).second)
                        entry.entityNames.push_back(tok);
                }
            }
        }
        else if (rtype == "appearanceAppearanceResource" || rtype == "entEntityTemplate")
        {
            for (const auto& s : strings)
            {
                ExtractBodyTagsFromString(s, textBodyTags);
                CheckTfTagsInString(s, entry.hasTfTag, entry.hasNonTfTag);
            }

            uint32_t maxSeg = std::min(rec.s1, std::min(segCnt, rec.s0 + 16u));
            for (uint32_t si = rec.s0 + 1; si < maxSeg; ++si)
            {
                if (!readSegment(segments[si], dataBuf))
                    continue;
                std::vector<std::string> bstrings;
                std::string dummyType;
                if (!ExtractCr2wStrings(dataBuf, dummyType, bstrings))
                    ExtractAsciiRuns(dataBuf, bstrings);

                for (const auto& bs : bstrings)
                {
                    if (bs.find(".mesh") != std::string::npos || bs.find(".MESH") != std::string::npos)
                        ExtractMeshPathsFromString(bs, seenMeshes, meshPaths);
                    ExtractBodyTagsFromString(bs, textBodyTags);
                    CheckTfTagsInString(bs, entry.hasTfTag, entry.hasNonTfTag);
                }
            }
        }
    }

    ResolveDynamicBodyTemplates(meshPaths, recordHashes, entry.dynamicBodies);
    entry.textBodyTags.assign(textBodyTags.begin(), textBodyTags.end());
    return entry;
}

void CompatScanner::Rescan()
{
    std::filesystem::path gameDir;
    {
        std::shared_lock lock(m_mutex);
        gameDir = m_gameDir;
    }
    if (gameDir.empty())
        return;

    std::filesystem::path modDir = gameDir / "archive" / "pc" / "mod";
    std::filesystem::path tweaksDir = gameDir / "r6" / "tweaks";
    std::filesystem::path cachePath = gameDir / "red4ext" / "plugins" / "AtelierBodyCompat" / "compat_cache.dat";

    std::vector<std::filesystem::path> archiveFiles;
    std::unordered_map<std::string, std::vector<std::string>> xlMap;
    std::error_code ec;
    if (std::filesystem::is_directory(modDir, ec))
    {
        for (const auto& entry : std::filesystem::directory_iterator(modDir, ec))
        {
            if (!entry.is_regular_file(ec))
                continue;
            std::string ext = ToLower(entry.path().extension().string());
            if (ext == ".archive")
            {
                archiveFiles.push_back(entry.path());
            }
            else if (ext == ".xl")
            {
                std::ifstream xlIn(entry.path());
                std::vector<std::string> lines;
                std::string ln;
                while (std::getline(xlIn, ln))
                {
                    ln = Trim(ln);
                    if (!ln.empty())
                        lines.push_back(std::move(ln));
                }
                xlMap[ToLower(entry.path().stem().string())] = std::move(lines);
            }
        }
    }

    // 1. Detect active body + Toggleable Feet
    std::string detectedBody = "vanilla";
    bool hasTf = false;
    static const std::regex activeTfRe(R"((?:toggleable[\-_]?feet|switch[\-_]?feet|vtk[\-_]?vanillahd[\-_]?body|[_.\-]tf[_.\-]))",
                                       std::regex::icase);
    std::vector<std::string> matchedBodies;
    for (const auto& ap : archiveFiles)
    {
        std::string fname = ap.filename().string();
        if (!hasTf && std::regex_search(fname, activeTfRe))
            hasTf = true;
        for (const auto& pat : GetActiveBodyArchivePatterns())
        {
            if (std::regex_search(fname, pat.re))
            {
                matchedBodies.push_back(pat.bodyId);
                break;
            }
        }
    }
    if (!matchedBodies.empty())
    {
        detectedBody = matchedBodies[0];
        for (const auto& b : matchedBodies)
        {
            if (b != "vanilla")
            {
                detectedBody = b;
                break;
            }
        }
    }

    // 2. Load/update archive metadata cache
    std::unordered_map<std::string, ArchiveCacheEntry> prevCache;
    LoadCache(cachePath, prevCache);
    std::unordered_map<std::string, ArchiveCacheEntry> currentCache;
    bool cacheDirty = false;

    for (const auto& ap : archiveFiles)
    {
        std::string key = ap.string();
        uint64_t fsz = std::filesystem::file_size(ap, ec);
        int64_t mt = std::filesystem::last_write_time(ap, ec).time_since_epoch().count();
        auto it = prevCache.find(key);
        if (it != prevCache.end() && it->second.fileSize == fsz && it->second.mtimeTicks == mt)
        {
            currentCache[key] = it->second;
        }
        else
        {
            EnsureOodleLoaded(gameDir);
            currentCache[key] = ScanArchiveFile(ap);
            cacheDirty = true;
        }
    }
    if (cacheDirty || currentCache.size() != prevCache.size())
        SaveCache(cachePath, currentCache);

    // 3. Index archives by entity name
    std::unordered_map<std::string, std::vector<const ArchiveCacheEntry*>> entityToArchives;
    for (const auto& [_, meta] : currentCache)
    {
        for (const auto& ent : meta.entityNames)
            entityToArchives[ToLower(ent)].push_back(&meta);
    }

    // 4. Parse all tweak YAMLs
    std::vector<YamlItemDef> yamlItems;
    if (std::filesystem::is_directory(tweaksDir, ec))
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(tweaksDir, ec))
        {
            if (!entry.is_regular_file(ec))
                continue;
            std::string ext = ToLower(entry.path().extension().string());
            if (ext == ".yaml" || ext == ".yml")
                ParseTweakYaml(entry.path(), yamlItems);
        }
    }

    // 5. Build TweakDBID -> ItemRecord map
    std::unordered_map<uint64_t, ItemRecord> newItems;
    newItems.reserve(yamlItems.size());

    for (const auto& item : yamlItems)
    {
        uint64_t tid = ComputeTweakDBID(item.tweakId);
        if (newItems.count(tid))
            continue;

        std::vector<const ArchiveCacheEntry*> matchedArchives;
        if (!item.entityName.empty())
        {
            auto it = entityToArchives.find(ToLower(item.entityName));
            if (it != entityToArchives.end())
                matchedArchives = it->second;
        }
        if (matchedArchives.empty())
        {
            std::string yStem = ToLower(std::filesystem::path(item.sourceYaml).stem().string());
            for (const auto& [_, meta] : currentCache)
            {
                if (ToLower(meta.filename).find(yStem) != std::string::npos)
                    matchedArchives.push_back(&meta);
            }
        }

        std::unordered_set<std::string> tier1Tags;
        bool hasTfTag = false;
        bool hasNonTfTag = false;

        for (const auto* meta : matchedArchives)
        {
            for (const auto& b : meta->dynamicBodies)
                tier1Tags.insert(b);
            for (const auto& b : meta->textBodyTags)
                tier1Tags.insert(b);
            if (meta->hasTfTag)
                hasTfTag = true;
            if (meta->hasNonTfTag)
                hasNonTfTag = true;

            std::string archStem = ToLower(std::filesystem::path(meta->filename).stem().string());
            std::string entLow = ToLower(item.entityName);
            for (const auto& [xlStem, xlLines] : xlMap)
            {
                if (archStem.find(xlStem) != std::string::npos || (!entLow.empty() && xlStem.find(entLow) != std::string::npos))
                {
                    for (const auto& ln : xlLines)
                    {
                        ExtractBodyTagsFromString(ln, tier1Tags);
                        CheckTfTagsInString(ln, hasTfTag, hasNonTfTag);
                    }
                }
            }
        }

        std::unordered_set<std::string> tier2Tags;
        ExtractBodyTagsFromString(item.tweakId, tier2Tags);
        ExtractBodyTagsFromString(item.appearanceName, tier2Tags);
        ExtractBodyTagsFromString(item.entityName, tier2Tags);
        ExtractBodyTagsFromString(item.sourceYaml, tier2Tags);
        CheckTfTagsInString(item.tweakId, hasTfTag, hasNonTfTag);
        CheckTfTagsInString(item.sourceYaml, hasTfTag, hasNonTfTag);
        for (const auto* meta : matchedArchives)
        {
            ExtractBodyTagsFromString(meta->filename, tier2Tags);
            CheckTfTagsInString(meta->filename, hasTfTag, hasNonTfTag);
        }

        // Slot checks
        std::string slotCombined = ToLower(item.baseRecord + " " + item.tweakId);
        for (const auto& sl : item.placementSlots)
            slotCombined += " " + ToLower(sl);

        bool isUniversal = ContainsAny(
            slotCombined,
            {"genericheadclothing", "genericfaceclothing", "outfitslots.head", "outfitslots.face", "outfitslots.eyes",
             "outfitslots.glasses", "outfitslots.mask", "outfitslots.hat", "outfitslots.earring",
             "outfitslots.necklace", "outfitslots.neckwear", "outfitslots.weapon", "attachmentslots.head",
             "attachmentslots.eyes", "equipmentarea.head", "equipmentarea.face", "equipmentarea.weapon",
             "genericweapon", "genericmelee"});

        bool isFeet = ContainsAny(
            slotCombined,
            {"genericfootclothing", "outfitslots.feet", "outfitslots.ankles", "attachmentslots.feet",
             "equipmentarea.feet"});

        ItemRecord rec;
        rec.tweakId = tid;
        rec.tweakName = item.tweakId;
        rec.isUniversal = isUniversal;
        rec.isFeet = isFeet;
        rec.hasTfTag = hasTfTag;
        rec.hasNonTfTag = hasNonTfTag;

        const auto& chosenTags = !tier1Tags.empty() ? tier1Tags : tier2Tags;
        if (!tier1Tags.empty())
            rec.confidence = 1;
        else if (!tier2Tags.empty())
            rec.confidence = 2;
        else
            rec.confidence = 3;

        if (!chosenTags.empty())
        {
            rec.supportedBodies.assign(chosenTags.begin(), chosenTags.end());
            std::sort(rec.supportedBodies.begin(), rec.supportedBodies.end(),
                      [](const std::string& a, const std::string& b) { return BodyOrderIndex(a) < BodyOrderIndex(b); });
            rec.supportedBodiesDisplay = FormatBodyList(rec.supportedBodies);
        }
        rec.sourceInfo = !matchedArchives.empty() ? matchedArchives[0]->filename : item.sourceYaml;

        newItems.emplace(tid, std::move(rec));
    }

    {
        std::unique_lock lock(m_mutex);
        m_detectedBodyId = std::move(detectedBody);
        m_hasToggleableFeet = hasTf;
        m_items = std::move(newItems);
    }
}

ItemQueryResult CompatScanner::QueryItem(uint64_t tweakDbId) const
{
    ItemQueryResult out;
    std::shared_lock lock(m_mutex);

    const std::string& activeBody =
        (!m_overrideBodyId.empty() && m_overrideBodyId != "auto") ? m_overrideBodyId : m_detectedBodyId;

    // Mask to lower 40 bits (CRC32 + length) in case TweakDBID has runtime base/offset bits in upper 24 bits
    uint64_t key = tweakDbId & 0xFFFFFFFFFFull;
    auto it = m_items.find(key);
    if (it == m_items.end())
    {
        out.status = CompatStatus::Unknown;
        out.confidence = 3;
        out.reason = "No body metadata indexed";
        return out;
    }

    const ItemRecord& rec = it->second;
    out.confidence = rec.confidence;
    out.isUniversal = rec.isUniversal;
    out.supportedBodies = rec.supportedBodiesDisplay;

    // Toggleable Feet status
    if (rec.isFeet)
    {
        if (rec.hasTfTag && rec.hasNonTfTag)
            out.tfStatus = TfStatus::Compatible;
        else if (rec.hasTfTag)
            out.tfStatus = m_hasToggleableFeet ? TfStatus::Compatible : TfStatus::Warning;
        else if (rec.hasNonTfTag)
            out.tfStatus = TfStatus::Compatible;
        else
            out.tfStatus = TfStatus::Unknown;
    }

    if (!rec.supportedBodies.empty())
    {
        bool matched = std::find(rec.supportedBodies.begin(), rec.supportedBodies.end(), activeBody) !=
                       rec.supportedBodies.end();
        if (matched)
        {
            out.status = CompatStatus::Compatible;
            out.reason = "Supports " + BodyIdToDisplayName(activeBody);
        }
        else
        {
            out.status = CompatStatus::Incompatible;
            out.reason = "Requires: " + rec.supportedBodiesDisplay;
        }
        return out;
    }

    if (rec.isUniversal)
    {
        out.status = CompatStatus::Compatible;
        out.reason = "Universal non-body slot";
        return out;
    }

    out.status = CompatStatus::Unknown;
    out.reason = "No explicit body tag found";
    return out;
}

} // namespace AtelierBodyCompat
