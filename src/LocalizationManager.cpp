#include "LocalizationManager.h"

namespace strtbl
{
    bool LocalizationManager::Initialize(Config config, std::string& outError)
    {
        m_config = std::move(config);

        if (!LoadLanguage(m_config.fallbackLanguage, m_fallbackTables, outError))
        {
            return false;
        }
        // 시작 언어가 폴백 언어와 같으면 이중 로드하지 않는다.
        if (m_config.language == m_config.fallbackLanguage)
        {
            m_tables = m_fallbackTables;
            return true;
        }
        return LoadLanguage(m_config.language, m_tables, outError);
    }

    bool LocalizationManager::SetLanguage(const std::string& language, std::string& outError)
    {
        TableMap next;
        if (!LoadLanguage(language, next, outError))
        {
            return false; // 실패 시 기존 언어 유지 (원자적 전환)
        }
        m_tables          = std::move(next);
        m_config.language = language;
        return true;
    }

    bool LocalizationManager::Reload(std::string& outError)
    {
        TableMap current;
        TableMap fallback;
        if (!LoadLanguage(m_config.language, current, outError) ||
            !LoadLanguage(m_config.fallbackLanguage, fallback, outError))
        {
            return false; // 실패 시 기존 테이블 유지
        }
        m_tables         = std::move(current);
        m_fallbackTables = std::move(fallback);
        return true;
    }

    std::string LocalizationManager::Text(const std::string& domain, std::string_view key) const
    {
        if (const auto it = m_tables.find(domain); it != m_tables.end())
        {
            if (const auto text = it->second.Find(key))
            {
                return std::string(*text);
            }
        }

        // 1차 폴백: 폴백 언어 (번역이 아직 없는 신규 키 대응)
        if (const auto it = m_fallbackTables.find(domain); it != m_fallbackTables.end())
        {
            if (const auto text = it->second.Find(key))
            {
                return std::string(*text);
            }
        }

        // 최종 폴백: 키 표식 — 누락을 화면에서 즉시 식별 (크래시/빈 문자열 방지)
        return "[" + domain + ":" + std::string(key) + "]";
    }

    uint32_t LocalizationManager::GetContentVersion(const std::string& domain) const
    {
        const auto it = m_tables.find(domain);
        return it != m_tables.end() ? it->second.GetContentVersion() : 0u;
    }

    bool LocalizationManager::LoadLanguage(const std::string& language, TableMap& outTables,
                                           std::string& outError) const
    {
        for (const std::string& domain : m_config.domains)
        {
            const std::string path = m_config.binDir + "/" + domain + "_" + language + ".bin";

            StringTable table;
            if (!table.Load(path, outError))
            {
                return false;
            }
            outTables.emplace(domain, std::move(table));
        }
        return true;
    }
}
