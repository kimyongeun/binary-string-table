#include "StringTable.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iterator>

namespace strtbl
{
    bool StringTable::Load(const std::string& filePath, std::string& outError)
    {
        std::ifstream file(filePath, std::ios::binary);
        if (!file)
        {
            outError = "파일 열기 실패: " + filePath;
            return false;
        }

        const std::vector<char> bytes((std::istreambuf_iterator<char>(file)),
                                      std::istreambuf_iterator<char>());

        // --- 헤더 검증 ---
        if (bytes.size() < sizeof(FileHeader))
        {
            outError = "파일이 헤더보다 작음: " + filePath;
            return false;
        }
        std::memcpy(&m_header, bytes.data(), sizeof(FileHeader));

        if (m_header.magic != kMagic)
        {
            outError = "매직 넘버 불일치(스트링 테이블 파일이 아님): " + filePath;
            return false;
        }
        if (m_header.formatVersion != kFormatVersion)
        {
            outError = "포맷 버전 불일치(툴/런타임 버전 확인 필요): " + filePath;
            return false;
        }

        const size_t expectedSize = sizeof(FileHeader)
                                  + sizeof(Entry) * m_header.entryCount
                                  + m_header.poolSize;
        if (bytes.size() != expectedSize)
        {
            outError = "파일 크기 불일치(손상 의심): " + filePath;
            return false;
        }

        // --- 본문 로드 ---
        // pack(1) 구조체를 정렬된 자체 버퍼로 복사해 두면
        // 이후 접근에서 미정렬(unaligned) 문제를 신경 쓰지 않아도 된다.
        m_entries.resize(m_header.entryCount);
        std::memcpy(m_entries.data(),
                    bytes.data() + sizeof(FileHeader),
                    sizeof(Entry) * m_header.entryCount);

        const auto poolBegin = bytes.begin() + sizeof(FileHeader) + sizeof(Entry) * m_header.entryCount;
        m_pool.assign(poolBegin, bytes.end());

        // --- 엔트리 범위 전수 검증 (손상 파일 방어) ---
        for (const Entry& entry : m_entries)
        {
            if (static_cast<size_t>(entry.offset) + entry.length > m_pool.size())
            {
                outError = "엔트리가 풀 범위를 벗어남(손상 의심): " + filePath;
                return false;
            }
        }
        return true;
    }

    std::optional<std::string_view> StringTable::Find(std::string_view key) const
    {
        const uint64_t hash = Fnv1a(key);

        const auto it = std::lower_bound(
            m_entries.begin(), m_entries.end(), hash,
            [](const Entry& entry, uint64_t value) { return entry.keyHash < value; });

        if (it == m_entries.end() || it->keyHash != hash)
        {
            return std::nullopt;
        }
        return std::string_view(m_pool.data() + it->offset, it->length);
    }
}
