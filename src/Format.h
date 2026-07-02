#pragma once
// ============================================================================
//  Format.h — 바이너리 스트링 테이블 공용 포맷 정의
//
//  변환 툴(tools/tablegen)과 런타임(src/StringTable)이 이 헤더 하나를 공유한다.
//  포맷이 바뀌면 kFormatVersion을 올리고, 런타임은 버전 불일치 시 로드를 거부한다.
//
//  파일 레이아웃 (리틀 엔디안):
//    [FileHeader]                      1개
//    [Entry x entryCount]              keyHash 오름차순 정렬 → 런타임 이진 탐색
//    [StringPool]                      UTF-8 원문 바이트 (널 문자 없음)
// ============================================================================
#include <cstdint>
#include <string_view>

namespace strtbl
{
    // 파일 선두 4바이트 "STBL"
    constexpr uint32_t kMagic         = 0x4C425453u;
    constexpr uint32_t kFormatVersion = 1u;

#pragma pack(push, 1)
    struct FileHeader
    {
        uint32_t magic;           // kMagic
        uint32_t formatVersion;   // 바이너리 구조 버전 (구조 변경 시 증가)
        uint32_t contentVersion;  // 콘텐츠 버전 (라이브 업데이트 비교용)
        char     language[8];     // "ko", "en" 등 (널 종료 보장)
        uint32_t entryCount;      // Entry 개수
        uint32_t poolSize;        // 문자열 풀 크기(바이트)
    };

    struct Entry
    {
        uint64_t keyHash;         // 키의 FNV-1a 64bit 해시
        uint32_t offset;          // 풀 내 시작 위치
        uint32_t length;          // UTF-8 바이트 길이 (널 미포함)
    };
#pragma pack(pop)

    // FNV-1a 64bit — 외부 의존성 없는 단순한 해시.
    // 해시 충돌은 변환 단계(tablegen)에서 전수 검사해 빌드를 실패시키므로,
    // 런타임은 해시 비교만으로 조회할 수 있다. (원본 키 문자열을 파일에 싣지 않음)
    constexpr uint64_t Fnv1a(std::string_view text)
    {
        uint64_t hash = 14695981039346656037ull;
        for (const unsigned char c : text)
        {
            hash ^= c;
            hash *= 1099511628211ull;
        }
        return hash;
    }
}
