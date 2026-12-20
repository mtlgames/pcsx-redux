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

#pragma once

#include <stddef.h>

namespace PCSX {

// agent-qa: demand-zero memory for big debugger tables (RAM/CD-ROM loggers, the debugger's maps). A
// zero-initialised array member writes every byte when its owner is constructed, which made each
// emulator hold ~110 MB of zeros for tools a scripted run never turns on. Pages here take RAM only
// once something writes to them, and clear() hands them back to the OS instead of writing zeros.
void *zeroedAlloc(size_t bytes);
void zeroedFree(void *p, size_t bytes);
void zeroedClear(void *p, size_t bytes);

template <typename T, size_t N>
class ZeroedArray {
  public:
    ZeroedArray() : m_data(static_cast<T *>(zeroedAlloc(bytes()))) {}
    ~ZeroedArray() { zeroedFree(m_data, bytes()); }
    ZeroedArray(const ZeroedArray &) = delete;
    ZeroedArray &operator=(const ZeroedArray &) = delete;
    static constexpr size_t size() { return N; }
    static constexpr size_t bytes() { return N * sizeof(T); }
    T *data() { return m_data; }
    const T *data() const { return m_data; }
    operator T *() { return m_data; }
    operator const T *() const { return m_data; }
    void clear() { zeroedClear(m_data, bytes()); }

  private:
    T *m_data;
};

}  // namespace PCSX
