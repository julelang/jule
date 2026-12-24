// Copyright 2022 The Jule Project Contributors. All rights reserved.
// Use of this source code is governed by a BSD 3-Clause
// license that can be found in the LICENSE file.

#ifndef __JULE_STR_HPP
#define __JULE_STR_HPP

// ADDITIONAL:
// https://github.com/julelang/jule/issues/121

#include <cstring>
#include <memory>
#include <string>
#include <utility>

#include "error.hpp"
#include "impl_flag.hpp"
#include "ptr.hpp"
#include "runtime.hpp"
#include "types.hpp"

// Built-in string type.
class __jule_String {
public:
    using buffer_t = __jule_Ptr<__jule_U8>;

    mutable __jule_String::buffer_t buffer;
    mutable __jule_U8 *_slice = nullptr;
    mutable __jule_Int _len = 0;

    static __jule_U8 *alloc(const __jule_Int len) noexcept {
        __jule_U8 *buf = static_cast<__jule_U8 *>(
            __jule_malloc(len * sizeof(__jule_U8), false));
        if (!buf) [[unlikely]] {
            __jule_panic((__jule_U8 *)"runtime: memory allocation failed for "
                                      "heap-array of string",
                         58);
        }
        return buf;
    }

    // Returns element by index.
    // Includes safety checking.
    // Designed for constant strings.
    static __jule_U8 at(const char *file, const __jule_U8 *s,
                        const __jule_Int n, const __jule_Int i) noexcept {
#ifndef __JULE_DISABLE__SAFETY
        if (n == 0 || i < 0 || n <= i) {
            __jule_String error;
            __JULE_WRITE_ERROR_INDEX_OUT_OF_RANGE(error, i, n);
            error += "\nruntime: string indexing with out of range index";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
        return s[i];
    }

    __jule_String(void) : _len(0) {};
    __jule_String(const __jule_String &src)
        : buffer(src.buffer), _slice(src._slice), _len(src._len) {}
    __jule_String(__jule_String &&src)
        : buffer(std::move(src.buffer)), _slice(src._slice), _len(src._len) {}
    __jule_String(const char *src, const __jule_Int &len)
        : __jule_String(reinterpret_cast<const __jule_U8 *>(src), len) {}
    __jule_String(const __jule_U8 *src, const __jule_Int &len)
        : __jule_String(src, src + len) {}
    __jule_String(const __jule_U8 *src)
        : __jule_String(
              src, src + std::strlen(reinterpret_cast<const char *>(src))) {}
    __jule_String(const std::string &src)
        : __jule_String(
              reinterpret_cast<const __jule_U8 *>(src.c_str()),
              reinterpret_cast<const __jule_U8 *>(src.c_str() + src.size())) {}
    __jule_String(const char *src)
        : __jule_String(reinterpret_cast<const __jule_U8 *>(src),
                        reinterpret_cast<const __jule_U8 *>(src) +
                            std::strlen(src)) {}

    __jule_String(const __jule_U8 *begin, const __jule_U8 *end) {
        this->_len = end - begin;
        if (this->_len == 0) {
            return;
        }
        auto buf = __jule_String::alloc(this->_len);
        this->buffer = __jule_String::buffer_t::make(buf);
        this->_slice = buf;
        (void)std::uninitialized_copy_n(begin, this->_len, this->_slice);
    }

    using Iterator = __jule_U8 *;
    using ConstIterator = const __jule_U8 *;

    constexpr Iterator begin(void) noexcept { return this->_slice; }

    constexpr ConstIterator begin(void) const noexcept { return this->_slice; }

    constexpr Iterator end(void) noexcept { return this->_slice + this->_len; }

    constexpr ConstIterator end(void) const noexcept {
        return this->_slice + this->_len;
    }

    constexpr Iterator hard_end(void) noexcept { return this->end(); }

    constexpr ConstIterator hard_end(void) const noexcept {
        return this->end();
    }

    constexpr __jule_Int len(void) const noexcept { return this->_len; }

    constexpr __jule_Bool empty(void) const noexcept { return this->_len == 0; }

    void dealloc(void) noexcept {
        this->_len = 0;
        this->buffer.dealloc();
    }

    ~__jule_String(void) noexcept { this->dealloc(); }

    // Low-level access to buffer.
    // No boundary checking, push byte to end of the buffer.
    // It will increase length.
    constexpr void push_back(const __jule_U8 b) noexcept {
        this->_slice[this->_len++] = b;
    }

    void mut_slice(const __jule_Int &start, const __jule_Int &end) noexcept {
        this->_slice += start;
        this->_len = end - start;
    }

    inline void mut_slice(const __jule_Int &start) noexcept {
        this->mut_slice(start, this->_len);
    }

    inline void mut_slice(void) noexcept { this->mut_slice(0, this->_len); }

    inline void safe_mut_slice(const char *file, const __jule_Int &start,
                               const __jule_Int &end) noexcept {
        this->slice_boundary_check(file, start, end);
        this->mut_slice(start, end);
    }

    inline void safe_mut_slice(const char *file,
                               const __jule_Int &start) noexcept {
        this->safe_mut_slice(file, start, this->_len);
    }

    inline void safe_mut_slice(const char *file) noexcept {
        this->safe_mut_slice(file, 0, this->_len);
    }

    __jule_String slice(const __jule_Int &start,
                        const __jule_Int &end) const noexcept {
        __jule_String s;
        s.buffer = this->buffer;
        s._len = end - start;
        s._slice = this->_slice + start;
        return s;
    }

    inline __jule_String slice(const __jule_Int &start) const noexcept {
        return this->slice(start, this->_len);
    }

    inline __jule_String slice(void) const noexcept {
        return this->slice(0, this->_len);
    }

    inline __jule_String safe_slice(const char *file, const __jule_Int &start,
                                    const __jule_Int &end) const noexcept {
        this->slice_boundary_check(file, start, end);
        return this->slice(start, end);
    }

    inline __jule_String safe_slice(const char *file,
                                    const __jule_Int &start) const noexcept {
        return this->safe_slice(file, start, this->_len);
    }

    inline __jule_String safe_slice(const char *file) const noexcept {
        return this->safe_slice(file, 0, this->_len);
    }

    inline __jule_U8 &at(const __jule_Int &index) noexcept {
        return this->_slice[index];
    }

    inline __jule_U8 &safe_at(const char *file,
                              const __jule_Int &index) noexcept {
        this->boundary_check(file, index);
        return this->_slice[index];
    }

    inline __jule_Bool equal(const char *s, const __jule_Int n) const noexcept {
        if (this->_len != n) {
            return false;
        }
        // The strings may contain the NUL byte, so the comparison must not stop
        // at it (strncmp does). The empty strings may have the null pointers.
        if (n == 0) {
            return true;
        }
        return std::memcmp(reinterpret_cast<const char *>(this->begin()), s,
                           static_cast<size_t>(n)) == 0;
    }

    inline __jule_U8 &operator[](const __jule_Int &index) noexcept {
        return this->at(index);
    }

    operator char *(void) const noexcept {
        return reinterpret_cast<char *>(this->_slice);
    }

    operator const char *(void) const noexcept {
        return reinterpret_cast<char *>(this->_slice);
    }

    inline operator std::string(void) const {
        return std::string(this->operator const char *(), this->_len);
    }

    __jule_String &operator+=(const __jule_String &str) {
        if (str._len == 0) {
            return *this;
        }
        auto buf = __jule_String::alloc(this->_len + str._len);
        (void)std::uninitialized_copy_n(this->begin(), this->_len, buf);
        (void)std::uninitialized_copy_n(str.begin(), str._len,
                                        buf + this->_len);
        auto len = this->_len + str._len;
        this->dealloc();
        this->buffer = __jule_String::buffer_t::make(buf);
        this->_slice = buf;
        this->_len = len;
        return *this;
    }

    __jule_String operator+(const __jule_String &str) const {
        if (str._len == 0) {
            return *this;
        }
        __jule_String s;
        s._len = this->_len + str._len;
        auto buf = __jule_String::alloc(s._len);
        s.buffer = __jule_String::buffer_t::make(buf);
        s._slice = buf;
        (void)std::uninitialized_copy_n(this->begin(), this->_len, s._slice);
        (void)std::uninitialized_copy_n(str.begin(), str._len,
                                        s._slice + this->_len);
        return s;
    }

    __jule_String &operator=(const __jule_String &str) {
        // Assignment to itself.
        if (this->buffer.alloc == str.buffer.alloc &&
            this->buffer.ref == str.buffer.ref) {
            this->_len = str._len;
            this->_slice = str._slice;
            return *this;
        }
        this->dealloc();
        this->buffer = str.buffer;
        this->_slice = str._slice;
        this->_len = str._len;
        return *this;
    }

    __jule_String &operator=(__jule_String &&str) {
        this->dealloc();
        this->buffer = std::move(str.buffer);
        this->_slice = str._slice;
        this->_len = str._len;
        return *this;
    }

    __jule_Bool operator==(const __jule_String &str) const noexcept {
        return this->_len == str._len &&
               (this->_len == 0 ||
                std::memcmp(this->begin(), str.begin(), this->_len) == 0);
    }

    inline __jule_Bool operator!=(const __jule_String &str) const noexcept {
        return !this->operator==(str);
    }

    __jule_Bool operator<(const __jule_String &str) const noexcept {
        return __jule_compareString((__jule_String *)this,
                                    (__jule_String *)&str) == -1;
    }

    inline __jule_Bool operator<=(const __jule_String &str) const noexcept {
        return __jule_compareString((__jule_String *)this,
                                    (__jule_String *)&str) <= 0;
    }

    __jule_Bool operator>(const __jule_String &str) const noexcept {
        return __jule_compareString((__jule_String *)this,
                                    (__jule_String *)&str) == +1;
    }

    inline __jule_Bool operator>=(const __jule_String &str) const noexcept {
        return __jule_compareString((__jule_String *)this,
                                    (__jule_String *)&str) >= 0;
    }

    inline void boundary_check(const char *file,
                               const __jule_Int &index) noexcept {
#ifndef __JULE_DISABLE__SAFETY
        if (this->empty() || index < 0 || this->len() <= index) {
            __jule_String error;
            __JULE_WRITE_ERROR_INDEX_OUT_OF_RANGE(error, index, this->len());
            error += "\nruntime: string indexing with out of range index";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
    }

    inline void slice_boundary_check(const char *file, const __jule_Int &start,
                                     const __jule_Int &end) const noexcept {
#ifndef __JULE_DISABLE__SAFETY
        if (start < 0 || end < 0 || start > end || end > this->_len) {
            __jule_String error;
            __JULE_WRITE_ERROR_SLICING_INDEX_OUT_OF_RANGE(error, start, end,
                                                          this->_len, "length");
            error += "\nruntime: string slicing with out of range indexes";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
    }
};

#endif // #ifndef __JULE_STRING_HPP