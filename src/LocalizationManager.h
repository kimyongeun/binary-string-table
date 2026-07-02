#pragma once
// ============================================================================
//  LocalizationManager — 다국어 로컬라이제이션 상위 계층
//
//  - 도메인별 테이블(ui, item, ...)을 "현재 언어"로 로드 (언어별 파일 분리
//    → 모바일에서 현재 언어 분량만 메모리에 올림)
//  - SetLanguage(): 런타임 언어 전환. 새 언어 로드가 전부 성공했을 때만
//    교체하는 원자적(all-or-nothing) 전환 — 실패해도 기존 언어 유지
//  - Text(): 현재 언어 → 폴백 언어 → "[domain:key]" 표식 순서의 누락 키 폴백.
//    크래시나 빈 문자열 대신 표식을 노출해 QA가 즉시 식별하게 한다.
//  - Reload(): 라이브 업데이트로 .bin이 갱신된 뒤 재로드(핫리로드)
// ============================================================================
#include "StringTable.h"

#include <map>
#include <string>
#include <vector>

namespace strtbl
{
    class LocalizationManager
    {
    public:
        struct Config
        {
            std::string              binDir;                  // .bin 디렉터리
            std::vector<std::string> domains;                 // { "ui", "item", ... }
            std::string              language;                // 시작 언어 (플랫폼 감지 결과가 들어오는 자리)
            std::string              fallbackLanguage = "en"; // 누락 키 1차 폴백 언어
        };

        bool Initialize(Config config, std::string& outError);

        // 런타임 언어 전환. 실패 시 false + 기존 언어 유지.
        bool SetLanguage(const std::string& language, std::string& outError);

        // 라이브 업데이트 반영용 재로드(핫리로드).
        bool Reload(std::string& outError);

        // 번역 조회: 현재 언어 → 폴백 언어 → "[domain:key]"
        std::string Text(const std::string& domain, std::string_view key) const;

        const std::string& GetLanguage() const { return m_config.language; }
        uint32_t           GetContentVersion(const std::string& domain) const;

    private:
        using TableMap = std::map<std::string, StringTable>; // domain → table

        bool LoadLanguage(const std::string& language, TableMap& outTables,
                          std::string& outError) const;

        Config   m_config;
        TableMap m_tables;         // 현재 언어
        TableMap m_fallbackTables; // 폴백 언어
    };
}
