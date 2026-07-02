#pragma once
// ============================================================================
//  StringTable — 단일 언어 · 단일 도메인 바이너리 테이블의 런타임 뷰
//
//  - Load() 한 번으로 파일 전체를 읽고, 이후 불변(immutable)
//  - Find()는 keyHash 이진 탐색 → O(log n), 할당 없음
//  - 반환되는 string_view는 이 테이블이 살아있는 동안 유효
// ============================================================================
#include "Format.h"

#include <optional>
#include <string>
#include <vector>

namespace strtbl
{
    class StringTable
    {
    public:
        // 실패 시 false를 반환하고 outError에 원인을 담는다.
        bool Load(const std::string& filePath, std::string& outError);

        // 키에 해당하는 번역 문자열. 없으면 nullopt (폴백 판단은 상위 계층 몫)
        std::optional<std::string_view> Find(std::string_view key) const;

        uint32_t         GetContentVersion() const { return m_header.contentVersion; }
        std::string_view GetLanguage() const       { return std::string_view(m_header.language); }
        size_t           GetEntryCount() const     { return m_entries.size(); }

    private:
        FileHeader         m_header{};
        std::vector<Entry> m_entries;   // keyHash 오름차순 (tablegen이 정렬 보장)
        std::vector<char>  m_pool;      // UTF-8 문자열 풀
    };
}
