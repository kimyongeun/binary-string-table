// ============================================================================
//  demo — 파이프라인 런타임 사용 예
//
//  시나리오:
//   1) 한국어로 초기화 (실제 게임에선 플랫폼 언어 감지 결과가 들어오는 자리)
//   2) 키 조회
//   3) 런타임 언어 전환 (ko → en)
//   4) 누락 키 폴백 확인 ("[domain:key]" 표식)
//   5) 핫리로드 + 콘텐츠 버전 확인 (라이브 업데이트 시나리오)
// ============================================================================
#include "../src/LocalizationManager.h"

#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
    void PrintAll(const strtbl::LocalizationManager& loc)
    {
        std::cout << "---- 현재 언어: " << loc.GetLanguage()
                  << " (ui contentVersion=" << loc.GetContentVersion("ui") << ") ----\n";
        std::cout << "ui:shop_title      = " << loc.Text("ui",   "shop_title")       << "\n";
        std::cout << "ui:btn_confirm     = " << loc.Text("ui",   "btn_confirm")      << "\n";
        std::cout << "ui:msg_welcome     = " << loc.Text("ui",   "msg_welcome")      << "\n";
        std::cout << "item:potion_name   = " << loc.Text("item", "item_potion_name") << "\n";
        std::cout << "item:potion_desc   = " << loc.Text("item", "item_potion_desc") << "\n";
    }
}

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // 한국어/일본어 UTF-8 콘솔 출력
#endif

    const std::string binDir = (argc > 1) ? argv[1] : "data_out";

    strtbl::LocalizationManager::Config config;
    config.binDir           = binDir;
    config.domains          = { "ui", "item" };
    config.language         = "ko";
    config.fallbackLanguage = "en";

    strtbl::LocalizationManager loc;
    std::string error;

    if (!loc.Initialize(std::move(config), error))
    {
        std::cerr << "초기화 실패: " << error << "\n";
        std::cerr << "먼저 실행:  tablegen data " << binDir << "\n";
        return 1;
    }

    // 1~2) 초기 언어 조회
    PrintAll(loc);

    // 3) 런타임 언어 전환
    if (!loc.SetLanguage("en", error))
    {
        std::cerr << "언어 전환 실패: " << error << "\n";
        return 1;
    }
    PrintAll(loc);

    // 4) 누락 키 폴백 — 크래시 대신 표식 반환
    std::cout << "---- 누락 키 폴백 ----\n";
    std::cout << "ui:no_such_key     = " << loc.Text("ui", "no_such_key") << "\n";

    // 5) 핫리로드 (라이브 업데이트로 .bin 교체 후 호출하는 상황)
    if (!loc.Reload(error))
    {
        std::cerr << "리로드 실패: " << error << "\n";
        return 1;
    }
    std::cout << "---- 핫리로드 후 ui contentVersion=" << loc.GetContentVersion("ui") << " ----\n";

    return 0;
}
