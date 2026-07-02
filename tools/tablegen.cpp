// ============================================================================
//  tablegen — CSV(번역 시트 내보내기) → 언어별 바이너리 스트링 테이블(.bin)
//
//  사용법:  tablegen <csv_dir> <out_dir> [contentVersion]
//  입력:    <csv_dir>/*.csv    첫 행 = key,ko,en,ja ...  (UTF-8, BOM 허용)
//  출력:    <out_dir>/<도메인>_<언어>.bin   (예: ui.csv → ui_ko.bin, ui_en.bin ...)
//
//  설계 원칙: "검증은 빌드 타임에, 런타임은 단순하게".
//  아래 항목은 변환 단계에서 전수 검사하며, 하나라도 걸리면 실패 종료한다.
//   - 중복 키
//   - FNV-1a 해시 충돌 (충돌 시 런타임 오동작 → 빌드에서 차단)
//   - 열 개수 불일치 / 빈 키 / 언어 코드 길이 초과
// ============================================================================
#include "../src/Format.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;
using namespace strtbl;

namespace
{
    // 따옴표 필드("..."), 이스케이프(""), 필드 내 쉼표를 지원하는 한 줄 CSV 파서.
    // (여러 줄에 걸친 필드는 이 샘플의 범위 밖 — README 참고)
    std::vector<std::string> ParseCsvLine(const std::string& line)
    {
        std::vector<std::string> fields;
        std::string field;
        bool inQuotes = false;

        for (size_t i = 0; i < line.size(); ++i)
        {
            const char c = line[i];
            if (inQuotes)
            {
                if (c == '"')
                {
                    if (i + 1 < line.size() && line[i + 1] == '"') { field += '"'; ++i; }
                    else                                           { inQuotes = false; }
                }
                else { field += c; }
            }
            else
            {
                if      (c == '"')  { inQuotes = true; }
                else if (c == ',')  { fields.push_back(std::move(field)); field.clear(); }
                else                { field += c; }
            }
        }
        fields.push_back(std::move(field));
        return fields;
    }

    std::vector<std::string> ReadLines(const fs::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        std::vector<std::string> lines;
        std::string line;
        while (std::getline(file, line))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back(); // CRLF 대응
            if (!lines.empty() || !line.empty()) lines.push_back(line);
        }
        // UTF-8 BOM 제거
        if (!lines.empty() && lines[0].size() >= 3 &&
            static_cast<unsigned char>(lines[0][0]) == 0xEF &&
            static_cast<unsigned char>(lines[0][1]) == 0xBB &&
            static_cast<unsigned char>(lines[0][2]) == 0xBF)
        {
            lines[0].erase(0, 3);
        }
        return lines;
    }

    // 한 언어 분량을 .bin으로 기록
    bool WriteTable(const fs::path& outPath, const std::string& language,
                    uint32_t contentVersion,
                    const std::vector<std::pair<uint64_t, std::string>>& hashAndText)
    {
        // keyHash 오름차순 정렬 → 런타임 이진 탐색의 전제조건
        std::vector<std::pair<uint64_t, std::string>> sorted = hashAndText;
        std::sort(sorted.begin(), sorted.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });

        std::vector<Entry> entries;
        std::string pool;
        entries.reserve(sorted.size());
        for (const auto& [hash, text] : sorted)
        {
            Entry entry{};
            entry.keyHash = hash;
            entry.offset  = static_cast<uint32_t>(pool.size());
            entry.length  = static_cast<uint32_t>(text.size());
            entries.push_back(entry);
            pool += text;
        }

        FileHeader header{};
        header.magic          = kMagic;
        header.formatVersion  = kFormatVersion;
        header.contentVersion = contentVersion;
        header.entryCount     = static_cast<uint32_t>(entries.size());
        header.poolSize       = static_cast<uint32_t>(pool.size());
        // 언어 코드 기록 (널 종료 보장 — 호출부에서 길이 검증 완료)
        language.copy(header.language, sizeof(header.language) - 1);

        std::ofstream out(outPath, std::ios::binary);
        if (!out)
        {
            std::cerr << "[tablegen] 출력 파일 열기 실패: " << outPath.string() << "\n";
            return false;
        }
        out.write(reinterpret_cast<const char*>(&header), sizeof(header));
        out.write(reinterpret_cast<const char*>(entries.data()),
                  static_cast<std::streamsize>(sizeof(Entry) * entries.size()));
        out.write(pool.data(), static_cast<std::streamsize>(pool.size()));
        return static_cast<bool>(out);
    }

    // CSV 파일 하나(=도메인 하나)를 언어별 .bin으로 변환
    bool ConvertDomain(const fs::path& csvPath, const fs::path& outDir, uint32_t contentVersion)
    {
        const std::string domain = csvPath.stem().string();
        const std::vector<std::string> lines = ReadLines(csvPath);
        if (lines.size() < 2)
        {
            std::cerr << "[tablegen] " << domain << ": 데이터 행이 없음\n";
            return false;
        }

        // --- 헤더 행: key,<lang1>,<lang2>... ---
        const std::vector<std::string> headerFields = ParseCsvLine(lines[0]);
        if (headerFields.size() < 2 || headerFields[0] != "key")
        {
            std::cerr << "[tablegen] " << domain << ": 첫 행은 'key,<언어>...' 형식이어야 함\n";
            return false;
        }
        const std::vector<std::string> languages(headerFields.begin() + 1, headerFields.end());
        for (const std::string& lang : languages)
        {
            if (lang.empty() || lang.size() >= sizeof(FileHeader{}.language))
            {
                std::cerr << "[tablegen] " << domain << ": 잘못된 언어 코드 '" << lang << "'\n";
                return false;
            }
        }

        // --- 데이터 행 파싱 + 빌드 타임 전수 검증 ---
        std::map<std::string, size_t>  keyToLine;  // 중복 키 검출
        std::map<uint64_t, std::string> hashToKey; // 해시 충돌 검출
        std::vector<std::vector<std::pair<uint64_t, std::string>>> perLanguage(languages.size());

        for (size_t lineNo = 1; lineNo < lines.size(); ++lineNo)
        {
            if (lines[lineNo].empty()) continue;

            const std::vector<std::string> fields = ParseCsvLine(lines[lineNo]);
            if (fields.size() != languages.size() + 1)
            {
                std::cerr << "[tablegen] " << domain << " " << (lineNo + 1)
                          << "행: 열 개수 불일치 (기대 " << languages.size() + 1
                          << ", 실제 " << fields.size() << ")\n";
                return false;
            }

            const std::string& key = fields[0];
            if (key.empty())
            {
                std::cerr << "[tablegen] " << domain << " " << (lineNo + 1) << "행: 빈 키\n";
                return false;
            }
            if (const auto [it, inserted] = keyToLine.emplace(key, lineNo + 1); !inserted)
            {
                std::cerr << "[tablegen] " << domain << ": 중복 키 '" << key
                          << "' (" << it->second << "행과 " << (lineNo + 1) << "행)\n";
                return false;
            }

            const uint64_t hash = Fnv1a(key);
            if (const auto [it, inserted] = hashToKey.emplace(hash, key); !inserted)
            {
                std::cerr << "[tablegen] " << domain << ": 해시 충돌! '" << it->second
                          << "' vs '" << key << "' — 키 이름 변경 필요\n";
                return false;
            }

            for (size_t langIndex = 0; langIndex < languages.size(); ++langIndex)
            {
                perLanguage[langIndex].emplace_back(hash, fields[langIndex + 1]);
            }
        }

        // --- 언어별 기록 ---
        for (size_t langIndex = 0; langIndex < languages.size(); ++langIndex)
        {
            const fs::path outPath = outDir / (domain + "_" + languages[langIndex] + ".bin");
            if (!WriteTable(outPath, languages[langIndex], contentVersion, perLanguage[langIndex]))
            {
                return false;
            }
            std::cout << "[tablegen] " << outPath.filename().string()
                      << "  (키 " << perLanguage[langIndex].size() << "개)\n";
        }
        return true;
    }
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // 한국어 등 UTF-8 콘솔 출력 (소스·데이터 모두 UTF-8)
#endif

    if (argc < 3)
    {
        std::cerr << "사용법: tablegen <csv_dir> <out_dir> [contentVersion]\n";
        return 1;
    }
    const fs::path csvDir  = argv[1];
    const fs::path outDir  = argv[2];
    const uint32_t version = argc > 3 ? static_cast<uint32_t>(std::stoul(argv[3])) : 1u;

    std::error_code ec;
    fs::create_directories(outDir, ec);

    bool anyCsv = false;
    for (const fs::directory_entry& entry : fs::directory_iterator(csvDir))
    {
        if (entry.path().extension() != ".csv") continue;
        anyCsv = true;
        if (!ConvertDomain(entry.path(), outDir, version))
        {
            return 1; // 검증 실패 = 빌드 실패 (오류를 런타임으로 넘기지 않는다)
        }
    }
    if (!anyCsv)
    {
        std::cerr << "[tablegen] CSV 파일이 없음: " << csvDir.string() << "\n";
        return 1;
    }
    std::cout << "[tablegen] 완료 (contentVersion=" << version << ")\n";
    return 0;
}
