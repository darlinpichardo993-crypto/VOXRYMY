#include "Harness/AllocationGuard.h"
#include <cstdlib>
#include <new>

namespace
{
thread_local bool tlTracking = false;
thread_local long tlCount = 0;

void* allocate (std::size_t size)
{
    if (tlTracking)
        ++tlCount;

    if (void* p = std::malloc (size != 0 ? size : 1))
        return p;

    throw std::bad_alloc();
}
} // namespace

void* operator new (std::size_t size)   { return allocate (size); }
void* operator new[] (std::size_t size) { return allocate (size); }
void operator delete (void* p) noexcept   { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept   { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

namespace vox::test
{
AllocationScope::AllocationScope() noexcept { tlCount = 0; tlTracking = true; }
AllocationScope::~AllocationScope() { tlTracking = false; }
long AllocationScope::allocations() const noexcept { return tlCount; }
} // namespace vox::test
