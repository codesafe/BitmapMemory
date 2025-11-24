

#include <Windows.h>
#include <vector>
#include <random>
#include <chrono>
#include <map>
#include <SDL3/SDL.h>
//#include <SDL3/SDL_main.h>

#include "memmanager.h"
//#include "util.h"

#pragma comment(lib, "SDL3.lib")
#pragma comment(lib, "SDL3_image.lib")
#pragma comment(lib, "SDL3_ttf.lib")

#pragma comment (lib, "winmm.lib")

// 할당된 메모리 정보를 저장하는 구조체
struct AllocInfo
{
    void* ptr;
    //std::chrono::steady_clock::time_point freeTime;
    unsigned long freeTime;
    SDL_Color color;
    size_t allocId;
};

// 랜덤 숫자 생성 함수
float getRandomFloat(float min, float max)
{
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(min, max);
    return dis(gen);
}

int getRandomInt(int min, int max)
{
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(min, max);
    return dis(gen);
}

// 랜덤 색상 생성 함수 (할당 ID를 시드로 사용하여 일관된 색상 생성)
SDL_Color generateColorForAllocId(size_t allocId)
{
    // allocId를 기반으로 HSV 색상 생성 후 RGB로 변환
    float hue = (allocId * 137.508f); // 황금각을 사용하여 색상 분포 개선
    hue = fmod(hue, 360.0f);

    float saturation = 0.7f + (allocId % 3) * 0.1f; // 0.7 ~ 0.9
    float value = 0.8f + (allocId % 2) * 0.15f;     // 0.8 ~ 0.95

    // HSV to RGB 변환
    float c = value * saturation;
    float x = c * (1.0f - fabs(fmod(hue / 60.0f, 2.0f) - 1.0f));
    float m = value - c;

    float r, g, b;
    if (hue < 60) { r = c; g = x; b = 0; }
    else if (hue < 120) { r = x; g = c; b = 0; }
    else if (hue < 180) { r = 0; g = c; b = x; }
    else if (hue < 240) { r = 0; g = x; b = c; }
    else if (hue < 300) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }

    return SDL_Color{
        static_cast<uint8_t>((r + m) * 255),
        static_cast<uint8_t>((g + m) * 255),
        static_cast<uint8_t>((b + m) * 255),
        255
    };
}

int main()
{
    const size_t POOL_SIZE = 1024 * 1024 * 16;
    const size_t BLOCK_SIZE = 1024;

    // SDL3 초기화
    const int WINDOW_WIDTH = 1024;
    const int WINDOW_HEIGHT = 1024;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        const char* err = SDL_GetError();
        std::cout << "SDL_Init failed. " << err << std::endl;
        
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Memory", WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    if (!window)
    {
        //util::LogOut("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer)
    {
        //util::LogOut("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    try
    {
        BitmapMemory allocator(POOL_SIZE, BLOCK_SIZE);
        std::vector<AllocInfo> allocations;
        std::map<size_t, SDL_Color> allocIdToColor;

        unsigned long lastAllocTime = timeGetTime();
        float nextAllocInterval = 0;

        // Bitmap 시각화를 위한 설정
        const size_t blockCount = allocator.getBlockCount();
        const int BLOCKS_PER_ROW = 128;
        const int BLOCK_VISUAL_SIZE = 6; // 각 블록을 표시할 픽셀 크기

        // 메인 루프
        bool running = true;
        while (running)
        {
            // 이벤트 처리
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT)
                {
                    running = false;
                }

                if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    if (event.key.key == SDLK_ESCAPE)
                        running = false;
                }
            }

            unsigned long currentTime = timeGetTime();

            // 메모리 해제 체크
            for (auto it = allocations.begin(); it != allocations.end(); )
            {
                if (currentTime >= it->freeTime)
                {
                    allocator.free(it->ptr);
                    //util::LogOut("Free : %d\n", it->allocId);

                    // 색상 맵에서 제거 (다른 할당에서 같은 ID를 사용할 수 있으므로)
                    allocIdToColor.erase(it->allocId);
                    it = allocations.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // 메모리 할당 체크

            if (currentTime >= nextAllocInterval)
            {
                // 100byte ~ 1KB 사이의 랜덤 크기 할당
                int allocSize = getRandomInt(1, 1024 * 30);
                void* ptr = allocator.alloc(allocSize);

                if (ptr != nullptr)
                {
                    // 할당 ID 가져오기 (헤더에서 읽기)
                    char* userPtr = static_cast<char*>(ptr);
                    char* headerPtr = userPtr - (sizeof(size_t) * 2);
                    size_t allocId = *((size_t*)headerPtr + 1);

                    // 색상 생성 및 저장
                    SDL_Color color = generateColorForAllocId(allocId);
                    allocIdToColor[allocId] = color;

                    unsigned long freeTime = currentTime + (unsigned long)(getRandomFloat(0.1f, 5) * 1000);

                    allocations.push_back({ ptr, freeTime, color, allocId });
                    //util::LogOut("Alloc : %d\n", allocId);
                }
                else
                    //util::LogOut("Alloc Error");

                //nextAllocInterval = currentTime + getRandomFloat(0.1f, 0.5f) * 1000;

                nextAllocInterval = currentTime + 50;
            }

            //util::LogOut("TIME : %ld\n", currentTime);

#if 1
            static unsigned long renderTime = 0;

            if (currentTime > renderTime)
            {
                // 렌더링
                SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
                SDL_RenderClear(renderer);

                // Bitmap 시각화
                int startY = 50;
                int startX = 20;

                for (size_t i = 0; i < blockCount; ++i)
                {
                    int row = (int)(i / BLOCKS_PER_ROW);
                    int col = (int)(i % BLOCKS_PER_ROW);

                    int x = startX + col * BLOCK_VISUAL_SIZE;
                    int y = startY + row * BLOCK_VISUAL_SIZE;

                    SDL_FRect rect = {
                        (float)x,
                        (float)y,
                        (float)(BLOCK_VISUAL_SIZE - 1),
                        (float)(BLOCK_VISUAL_SIZE - 1)
                    };

                    // 비트맵 상태와 할당 ID에 따라 색상 설정
                    if (allocator.isBitSetPublic(i))
                    {
                        // 할당된 블록 - 해당 할당 ID의 색상 사용
                        size_t allocId = allocator.getAllocId(i);
                        if (allocIdToColor.find(allocId) != allocIdToColor.end())
                        {
                            SDL_Color color = allocIdToColor[allocId];
                            SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
                        }
                        else
                        {
                            // 색상 정보가 없으면 기본 빨간색
                            SDL_SetRenderDrawColor(renderer, 255, 100, 100, 255);
                        }
                    }
                    else
                    {
                        // 비어있음 - 어두운 회색
                        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
                    }

                    SDL_RenderFillRect(renderer, &rect);
                }

                renderTime = currentTime + 500;
                SDL_RenderPresent(renderer);
            }
#endif

        }

        // 종료 전 모든 메모리 해제
        for (auto& alloc : allocations)
        {
            allocator.free(alloc.ptr);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // SDL 정리
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
