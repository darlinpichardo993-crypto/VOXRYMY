#pragma once

namespace vox::test
{
/** Counts global operator-new calls made by the *current thread* while in scope.
    The replacement operator new lives in AllocationGuard.cpp (test executable only). */
class AllocationScope
{
public:
    AllocationScope() noexcept;
    ~AllocationScope();
    AllocationScope (const AllocationScope&) = delete;
    AllocationScope& operator= (const AllocationScope&) = delete;

    long allocations() const noexcept;
};
} // namespace vox::test
