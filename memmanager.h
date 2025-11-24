#include <iostream>
#include <vector>
#include <cstdint>
#include <cmath>
#include <stdexcept>


class BitmapMemory 
{
private:
    char* m_pool;
    std::vector<uint8_t> m_bitmap;
    std::vector<size_t> m_blockAllocId; // 각 블록의 할당 ID 추적
    size_t m_poolSize;
    size_t m_blockSize;
    size_t m_blockCount;
    size_t m_bitmapSize;
    size_t m_nextAllocId; // 다음 할당 ID

    const size_t HEADER_SIZE = sizeof(size_t) * 2; // size + allocId

    void setBit(size_t index) 
    {
        m_bitmap[index / 8] |= (1 << (index % 8));
    }

    void clearBit(size_t index) 
    {
        m_bitmap[index / 8] &= ~(1 << (index % 8));
    }

    bool isBitSet(size_t index) 
    {
        return (m_bitmap[index / 8] & (1 << (index % 8))) != 0;
    }

    void setBits(size_t startIndex, size_t count) 
    {
        for (size_t i = 0; i < count; ++i) 
        {
            setBit(startIndex + i);
        }
    }

    void clearBits(size_t startIndex, size_t count) 
    {
        for (size_t i = 0; i < count; ++i) 
        {
            clearBit(startIndex + i);
        }
    }

    size_t findFirstContiguousFreeBlocks(size_t numBlocks) 
    {
        if (numBlocks == 0 || numBlocks > m_blockCount) 
        {
            return (size_t)-1;
        }

        size_t consecutiveFreeCount = 0;
        for (size_t i = 0; i < m_blockCount; ++i) 
        {
            if (!isBitSet(i)) 
            {
                consecutiveFreeCount++;
                if (consecutiveFreeCount == numBlocks) 
                {
                    return i - numBlocks + 1;
                }
            }
            else 
            {
                consecutiveFreeCount = 0;
            }
        }
        return (size_t)-1;
    }


public:
    BitmapMemory(size_t poolSize, size_t blockSize) : m_poolSize(poolSize), m_blockSize(blockSize), m_nextAllocId(1)
    {

        m_blockCount = m_poolSize / m_blockSize;
        m_bitmapSize = (m_blockCount + 7) / 8;

        m_pool = new char[m_poolSize];

        m_bitmap.resize(m_bitmapSize, 0);
        m_blockAllocId.resize(m_blockCount, 0); // 0 = 할당되지 않음

        std::cout << "Variable Allocator initialized." << std::endl;
        std::cout << "Pool Size: " << m_poolSize << " B, Block Size: " << m_blockSize
            << " B, Total Blocks: " << m_blockCount << std::endl;
    }

    ~BitmapMemory() 
    {
        delete[] m_pool;
    }

    BitmapMemory(const BitmapMemory&) = delete;
    BitmapMemory& operator=(const BitmapMemory&) = delete;

    void* alloc(size_t requestSize) 
    {
        if (requestSize == 0) 
            return nullptr;

        // memsize + header size
        size_t totalRequiredBytes = requestSize + HEADER_SIZE;

        size_t numBlocksNeeded = (totalRequiredBytes + m_blockSize - 1) / m_blockSize;

        size_t startIndex = findFirstContiguousFreeBlocks(numBlocksNeeded);

        if (startIndex == (size_t)-1) 
        {
            std::cout << "Allocation failed: Not enough contiguous space for "
                << requestSize << " bytes (" << numBlocksNeeded << " blocks)." << std::endl;
            return nullptr;
        }

        setBits(startIndex, numBlocksNeeded);

        // 현재 할당 ID 저장
        size_t currentAllocId = m_nextAllocId++;
        for (size_t i = 0; i < numBlocksNeeded; ++i)
        {
            m_blockAllocId[startIndex + i] = currentAllocId;
        }

        char* blockStart = m_pool + (startIndex * m_blockSize);
        *(size_t*)blockStart = numBlocksNeeded;
        *((size_t*)blockStart + 1) = currentAllocId; // 할당 ID 저장

        void* userPtr = (void*)(blockStart + HEADER_SIZE);

        std::cout << "Allocated " << requestSize << " bytes (" << numBlocksNeeded
            << " blocks) at block " << startIndex << ". AllocID: " << currentAllocId << std::endl;
        return userPtr;
    }

    void free(void* ptr) 
    {
        if (ptr == nullptr) 
            return;

        char* userPtr = static_cast<char*>(ptr);
        char* headerPtr = userPtr - HEADER_SIZE;

        if (headerPtr < m_pool || headerPtr >= m_pool + m_poolSize) 
        {
            std::cout << "Free failed: Invalid pointer (out of pool range)." << std::endl;
            return;
        }

        size_t offset = headerPtr - m_pool;
        if (offset % m_blockSize != 0) 
        {
            std::cout << "Free failed: Invalid pointer (not aligned)." << std::endl;
            return;
        }

        size_t numBlocks = *(size_t*)headerPtr;
        size_t allocId = *((size_t*)headerPtr + 1);

        size_t startIndex = offset / m_blockSize;

        clearBits(startIndex, numBlocks);

        // 할당 ID 초기화
        for (size_t i = 0; i < numBlocks; ++i)
        {
            m_blockAllocId[startIndex + i] = 0;
        }

        std::cout << "Freed " << numBlocks << " blocks starting from index "
            << startIndex << " AllocID: " << allocId << std::endl;
    }

    // Bitmap 상태를 가져오는 함수 추가
    const std::vector<uint8_t>& getBitmap() const
    {
        return m_bitmap;
    }

    size_t getBlockCount() const
    {
        return m_blockCount;
    }

    size_t getBitmapSize() const
    {
        return m_bitmapSize;
    }

    bool isBitSetPublic(size_t index) const
    {
        if (index >= m_blockCount)
            return false;
        return (m_bitmap[index / 8] & (1 << (index % 8))) != 0;
    }

    size_t getAllocId(size_t blockIndex) const
    {
        if (blockIndex >= m_blockCount)
            return 0;
        return m_blockAllocId[blockIndex];
    }
};

