// Threads. Every Xbox thread is a real Windows thread with an XThread context bound to it.
#include "kernel/kexports.h"
#include "kernel/nt.h"
#include "image.h"
#include "xbe.h"
#include "xthread.h"

#include <algorithm>
#include <intrin.h>
#include <mutex>
#include <vector>

namespace {

constexpr uint32_t MIN_HOST_STACK = 1u << 20; // Xbox stacks are small; host code called from them needs more

DWORD WINAPI xbox_thread_main(void *param)
{
    XThread *t = (XThread *)param;
    xthread_bind(t);
    logf("thread '%s' start: routine 0x%08x context 0x%08x system 0x%08x tls %u", t->name, t->start_routine, t->start_context,
         t->system_routine, t->tls_size);
    if (t->system_routine)
        ((XPKSYSTEM_ROUTINE)(uintptr_t)t->system_routine)((XPKSTART_ROUTINE)(uintptr_t)t->start_routine,
                                                          (void *)(uintptr_t)t->start_context);
    else if (t->cdecl_entry) // boot thread: the XBE entry point is cdecl with no arguments
        ((void(__cdecl *)())(uintptr_t)t->start_routine)();
    else
        ((XPKSTART_ROUTINE)(uintptr_t)t->start_routine)((void *)(uintptr_t)t->start_context);
    logf("thread '%s' returned", t->name);
    xthread_mark_terminated(t, 0);
    return 0;
}

int host_priority(int32_t xbox_increment)
{
    if (xbox_increment >= 15) return THREAD_PRIORITY_TIME_CRITICAL;
    if (xbox_increment <= -15) return THREAD_PRIORITY_IDLE;
    if (xbox_increment > 2) return THREAD_PRIORITY_HIGHEST;
    if (xbox_increment < -2) return THREAD_PRIORITY_LOWEST;
    return xbox_increment; // -2..2 map 1:1 (THREAD_PRIORITY_LOWEST..HIGHEST)
}

std::atomic<int> g_thread_counter;

} // namespace

NTSTATUS kthread_create(HANDLE *out_handle, DWORD *out_tid, uint32_t stack_size, uint32_t tls_size, uint32_t start_routine,
                        uint32_t start_context, uint32_t system_routine, bool suspended, const char *name, bool cdecl_entry)
{
    XThread *t = xthread_create_context(tls_size);
    t->cdecl_entry = cdecl_entry;
    t->start_routine = start_routine;
    t->start_context = start_context;
    t->system_routine = system_routine;
    if (name)
        snprintf(t->name, sizeof t->name, "%s", name);
    else
        snprintf(t->name, sizeof t->name, "xbox-%d", ++g_thread_counter);
    DWORD tid = 0;
    SIZE_T stack = stack_size < MIN_HOST_STACK ? MIN_HOST_STACK : stack_size;
    HANDLE h = CreateThread(nullptr, stack, xbox_thread_main, t, CREATE_SUSPENDED | STACK_SIZE_PARAM_IS_A_RESERVATION, &tid);
    if (!h) {
        logf("[k] CreateThread for '%s' (stack 0x%lx) failed: error %lu", t->name, (unsigned long)stack, GetLastError());
        return XSTATUS_NO_MEMORY;
    }
    t->host_handle = h;
    t->host_tid = tid;
    xthread_register(t);
    HANDLE dup = nullptr;
    DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS);
    if (out_handle) *out_handle = dup;
    else CloseHandle(dup);
    if (out_tid) *out_tid = tid;
    if (!suspended) ResumeThread(h);
    return XSTATUS_SUCCESS;
}

namespace xk {

NTSTATUS __stdcall PsCreateSystemThreadEx(HANDLE *ThreadHandle, uint32_t ThreadExtensionSize, uint32_t KernelStackSize,
                                          uint32_t TlsDataSize, uint32_t *ThreadId, void *StartRoutine, void *StartContext,
                                          BOOLEAN CreateSuspended, BOOLEAN DebuggerThread, void *SystemRoutine)
{
    DWORD tid = 0;
    NTSTATUS s = kthread_create(ThreadHandle, &tid, KernelStackSize, TlsDataSize, (uint32_t)(uintptr_t)StartRoutine,
                                (uint32_t)(uintptr_t)StartContext, (uint32_t)(uintptr_t)SystemRoutine, CreateSuspended != 0, nullptr);
    if (ThreadId) *ThreadId = tid;
    logf("[k] PsCreateSystemThreadEx(ext 0x%x, stack 0x%x, tls 0x%x, start %s, ctx %p, suspended %u, system %s) -> 0x%08x tid %lu "
         "handle %p",
         ThreadExtensionSize, KernelStackSize, TlsDataSize, sym_name((uint32_t)(uintptr_t)StartRoutine).c_str(), StartContext,
         CreateSuspended, sym_name((uint32_t)(uintptr_t)SystemRoutine).c_str(), s, tid, ThreadHandle ? *ThreadHandle : nullptr);
    return s;
}

void __stdcall PsTerminateSystemThread(NTSTATUS ExitStatus)
{
    XThread *t = xthread_current();
    logf("[k] PsTerminateSystemThread(0x%08x) thread '%s'", ExitStatus, t->name);
    if (t->holds_dispatch_lock) xthread_lower_irql(0);
    xthread_mark_terminated(t, ExitStatus);
    ExitThread((DWORD)ExitStatus);
}

int32_t __stdcall KeQueryBasePriorityThread(void *Thread)
{
    KTRACE("%p", Thread);
    XThread *t = xthread_from_kthread(Thread);
    return t ? t->base_priority : 0;
}

int32_t __stdcall KeSetBasePriorityThread(void *Thread, int32_t Increment)
{
    KTRACE("%p, %d", Thread, Increment);
    XThread *t = xthread_from_kthread(Thread);
    if (!t) {
        logf("[k] KeSetBasePriorityThread: unknown thread object %p", Thread);
        return 0;
    }
    int32_t old = t->base_priority;
    // which priorities the game asks for (docs/07 #7): each thread and value once
    static std::mutex mu;
    static std::vector<std::pair<XThread *, int32_t>> seen;
    {
        std::lock_guard<std::mutex> lk(mu);
        if (seen.size() < 64 && std::find(seen.begin(), seen.end(), std::make_pair(t, Increment)) == seen.end()) {
            seen.push_back({t, Increment});
            logf("[k] thread '%s' base priority %d -> %d (host %d), from %08x", t->name, old, Increment, host_priority(Increment),
                 (uint32_t)(uintptr_t)_ReturnAddress());
        }
    }
    t->base_priority = Increment;
    if (t->host_handle) SetThreadPriority(t->host_handle, host_priority(Increment));
    return old;
}

NTSTATUS __stdcall KeDelayExecutionThread(uint8_t WaitMode, BOOLEAN Alertable, LARGE_INTEGER *Interval)
{
    KTRACE("%u, %u, %lld", WaitMode, Alertable, Interval ? Interval->QuadPart : 0LL);
    return host::NtDelayExecution(Alertable, Interval);
}

void __stdcall KeStallExecutionProcessor(uint32_t MicroSeconds)
{
    KTRACE("%u", MicroSeconds);
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    int64_t ticks = (int64_t)MicroSeconds * f.QuadPart / 1000000;
    do {
        YieldProcessor();
        QueryPerformanceCounter(&b);
    } while (b.QuadPart - a.QuadPart < ticks);
}

NTSTATUS __stdcall NtResumeThread(HANDLE ThreadHandle, uint32_t *PreviousSuspendCount)
{
    KTRACE("%p", ThreadHandle);
    ULONG prev = 0;
    NTSTATUS s = host::NtResumeThread(ThreadHandle, &prev);
    if (PreviousSuspendCount) *PreviousSuspendCount = prev;
    return s;
}

// Where a suspended thread may stay: in the program's own code, or asleep in a wait of the kernel calls (they hold no lock).
// Anywhere else it can hold a lock of Windows' or the loader's, the heap's for one, and everybody stops at that.
static bool safe_to_hold(HANDLE thread)
{
    CONTEXT c = {};
    c.ContextFlags = CONTEXT_CONTROL;
    if (!GetThreadContext(thread, &c)) return true;
    const Xbe *x = image_xbe();
    if (x && c.Eip >= x->base && c.Eip < x->base + x->size_of_image) return true;
    static const uint32_t waits[] = {
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtDelayExecution"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtWaitForSingleObject"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtWaitForMultipleObjects"),
        (uint32_t)(uintptr_t)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSuspendThread")};
    for (uint32_t w : waits)
        if (w && c.Eip >= w && c.Eip < w + 16) return true; // the system call's stub
    return false;
}

// CRI's library (Dead or Alive 3) suspends its other threads at any moment. One was caught in the heap as it started: the
// vertical blank thread then waited for the heap's lock and the game for a vertical blank (run/r072_doa3). So a thread found
// in the middle of host code goes on and is tried again. The caller may run at a higher priority on the same processor:
// it sleeps in between.
NTSTATUS __stdcall NtSuspendThread(HANDLE ThreadHandle, uint32_t *PreviousSuspendCount)
{
    KTRACE("%p", ThreadHandle);
    ULONG prev = 0;
    NTSTATUS s = host::NtSuspendThread(ThreadHandle, &prev);
    if (NT_OK(s) && prev == 0 && GetThreadId(ThreadHandle) != GetCurrentThreadId()) {
        int tries = 0;
        while (!safe_to_hold(ThreadHandle)) {
            if (++tries > 200) {
                KNOTE_ONCE("NtSuspendThread: the thread stayed in host code for 200 tries, held there");
                break;
            }
            ULONG count = 0;
            host::NtResumeThread(ThreadHandle, &count);
            Sleep(tries < 4 ? 0 : 1);
            s = host::NtSuspendThread(ThreadHandle, &prev);
            if (!NT_OK(s) || prev) break; // ended, or suspended by another meanwhile
        }
        if (tries) KNOTE_ONCE("NtSuspendThread: the thread was in host code, held after %d more tries", tries);
    }
    if (PreviousSuspendCount) *PreviousSuspendCount = prev;
    return s;
}

NTSTATUS __stdcall NtYieldExecution()
{
    KTRACE("");
    return host::NtYieldExecution();
}

NTSTATUS __stdcall ObReferenceObjectByHandle(HANDLE Handle, void *ObjectType, void **ReturnedObject)
{
    KTRACE("%p, %p, %p", Handle, ObjectType, ReturnedObject);
    if (ObjectType == PsThreadObjectType || ObjectType == nullptr) {
        if (XThread *t = xthread_from_handle(Handle)) {
            *ReturnedObject = xthread_kthread(t);
            return XSTATUS_SUCCESS;
        }
        if (ObjectType) {
            logf("[k] ObReferenceObjectByHandle(%p): not a known thread handle", Handle);
            return XSTATUS_INVALID_HANDLE;
        }
    }
    if (ObjectType == ExEventObjectType) {
        if (void *e = ksync_event_object(Handle)) {
            *ReturnedObject = e;
            return XSTATUS_SUCCESS;
        }
    }
    logf("[k] ObReferenceObjectByHandle(%p, type %p): object type not supported yet", Handle, ObjectType);
    *ReturnedObject = nullptr;
    return XSTATUS_OBJECT_TYPE_MISMATCH;
}

void __fastcall ObfDereferenceObject(void *Object) { KTRACE("%p", Object); }

} // namespace xk
