/*

MIT License

Copyright (c) 2026 PCSX-Redux authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

*/

#include "support/zeroedarray.h"

#include <new>

#ifdef _WIN32
#include <windows.h>

void *PCSX::zeroedAlloc(size_t bytes) {
    void *p = VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!p) throw std::bad_alloc();
    return p;
}

void PCSX::zeroedFree(void *p, size_t) { VirtualFree(p, 0, MEM_RELEASE); }

void PCSX::zeroedClear(void *p, size_t bytes) {
    // Decommitted then committed again: the pages read as zero and take no RAM until written.
    VirtualFree(p, bytes, MEM_DECOMMIT);
    if (!VirtualAlloc(p, bytes, MEM_COMMIT, PAGE_READWRITE)) throw std::bad_alloc();
}
#else
#include <sys/mman.h>

void *PCSX::zeroedAlloc(size_t bytes) {
    void *p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) throw std::bad_alloc();
    return p;
}

void PCSX::zeroedFree(void *p, size_t bytes) { munmap(p, bytes); }

void PCSX::zeroedClear(void *p, size_t bytes) {
    // A fresh anonymous mapping over the old one: zero pages, no RAM until written.
    if (mmap(p, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) {
        throw std::bad_alloc();
    }
}
#endif
