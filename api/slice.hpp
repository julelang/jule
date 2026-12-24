// Copyright 2022 The Jule Project Contributors. All rights reserved.
// Use of this source code is governed by a BSD 3-Clause
// license that can be found in the LICENSE file.

#ifndef __JULE_SLICE_HPP
#define __JULE_SLICE_HPP

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <type_traits>

#include "error.hpp"
#include "ptr.hpp"
#include "runtime.hpp"
#include "string.hpp"
#include "types.hpp"

// Built-in slice type.
template <typename Item> class __jule_Slice {
public:
    mutable __jule_Ptr<Item> data;
    mutable Item *_slice = nullptr;
    mutable __jule_Int _len = 0;
    mutable __jule_Int _cap = 0;

    static __jule_Slice<Item> alloc(const __jule_Int &len,
                                    const __jule_Int &cap) noexcept {
        if (len < 0) {
            __jule_panic(
                (__jule_U8
                     *)"runtime: []T: slice allocation length lower than zero",
                53);
        }
        if (cap < 0) {
            __jule_panic((__jule_U8 *)"runtime: []T: slice allocation capacity "
                                      "lower than zero",
                         55);
        }
        if (len > cap) {
            __jule_panic((__jule_U8 *)"runtime: []T: slice allocation length "
                                      "greater than capacity",
                         59);
        }
        __jule_Slice<Item> buffer;
        buffer.alloc_new(len, cap);
        return buffer;
    }

    static __jule_Slice<Item> alloc(const __jule_Int &len) noexcept {
        return __jule_Slice<Item>::alloc(len, len);
    }

    static __jule_Slice<Item> filled(const __jule_Int &len,
                                     const __jule_Int &cap, const Item &item) {
        __jule_Slice<Item> slice = __jule_Slice<Item>::alloc(len, cap);
        std::uninitialized_fill_n(slice.begin(), slice.cap(), item);
        return slice;
    }

    static __jule_Slice<Item> filled(const __jule_Int &len, const Item &item) {
        return __jule_Slice<Item>::filled(len, len, item);
    }

    static __jule_Slice<Item> make(std::initializer_list<Item> src) {
        const std::size_t n = src.size();

        __jule_Slice<Item> slice;
        slice.alloc_new(n, n);

        if (n != 0) {
            std::uninitialized_copy_n(src.begin(), n, slice.begin());
        }

        return slice;
    }

    __jule_Slice(void) = default;
    __jule_Slice(const std::nullptr_t) : __jule_Slice() {}

    __jule_Slice(const __jule_Slice<Item> &src) noexcept {
        this->__get_copy(src);
    }

    __jule_Slice(__jule_Slice<Item> &&src) noexcept { this->__get_copy(src); }

    ~__jule_Slice(void) noexcept { this->dealloc(); }

    // Copy content from source.
    inline void __get_copy(const __jule_Slice<Item> &src) noexcept {
        this->_len = src._len;
        this->_cap = src._cap;
        this->data = src.data;
        this->_slice = src._slice;
    }

    // Copy content from source.
    inline void __get_copy(__jule_Slice<Item> &&src) noexcept {
        this->_len = src._len;
        this->_cap = src._cap;
        this->data = std::move(src.data);
        this->_slice = src._slice;
    }

    // Frees memory. Unsafe function, not includes any safety checking for
    // heap allocations are valid or something like that.
    void __free(void) noexcept {
        if constexpr (!std::is_trivially_destructible_v<Item>) {
            std::destroy_n(this->data.alloc, this->_cap);
        }
        __jule_free(this->data.alloc);
        this->data.alloc = nullptr;
        this->_slice = nullptr;

        __jule_RCFree(this->data.ref);
        this->data.ref = nullptr;

        this->_len = 0;
        this->_cap = 0;
    }

    void dealloc(void) noexcept {
#ifdef __JULE_DISABLE__REFERENCE_COUNTING
        this->data.dealloc();
#else
        if (!this->data.ref) {
            this->_len = 0;
            this->_cap = 0;
            this->data.ref = nullptr;
            this->data.alloc = nullptr;
            this->_slice = nullptr;
            return;
        }
        if (__jule_RCDrop(this->data.ref)) {
            this->_len = 0;
            this->_cap = 0;
            this->data.ref = nullptr;
            this->data.alloc = nullptr;
            this->_slice = nullptr;
            return;
        }
        this->__free();
#endif // __JULE_DISABLE__REFERENCE_COUNTING
    }

    void alloc_new(const __jule_Int &len, const __jule_Int &cap) {
        this->dealloc();

        Item *alloc =
            static_cast<Item *>(__jule_malloc(cap * sizeof(Item), false));
        if (!alloc) [[unlikely]] {
            __jule_panic((__jule_U8 *)"runtime: memory allocation failed for "
                                      "heap-array of slice",
                         57);
        }
#ifdef __JULE_DISABLE__REFERENCE_COUNTING
        this->data = __jule_Ptr<Item>::make(alloc, nullptr);
#else
        this->data = __jule_Ptr<Item>::make(alloc);
#endif
        this->_len = len;
        this->_cap = cap;
        this->_slice = alloc;
    }

    using Iterator = Item *;
    using ConstIterator = const Item *;

    constexpr Iterator begin(void) noexcept { return this->_slice; }

    constexpr ConstIterator begin(void) const noexcept { return this->_slice; }

    constexpr Iterator end(void) noexcept { return this->_slice + this->_len; }

    constexpr ConstIterator end(void) const noexcept {
        return this->_slice + this->_len;
    }

    constexpr Iterator hard_end(void) noexcept {
        return this->_slice + this->_cap;
    }

    constexpr ConstIterator hard_end(void) const noexcept {
        return this->_slice + this->_cap;
    }

    inline void mut_slice(const __jule_Int &start, const __jule_Int &end,
                          const __jule_Int &cap) const noexcept {
        this->_slice = this->_slice + start;
        this->_len = end - start;
        this->_cap = cap - start;
    }

    inline void mut_slice(const __jule_Int &start,
                          const __jule_Int &end) const noexcept {
        this->_slice += start;
        this->_cap -= start;
        this->_len = end - start;
    }

    inline void mut_slice(const __jule_Int &start) const noexcept {
        this->mut_slice(start, this->len());
    }

    inline void mut_slice(void) const noexcept {
        return this->mut_slice(0, this->len());
    }

    inline void safe_mut_slice(const char *file, const __jule_Int &start,
                               const __jule_Int &end,
                               const __jule_Int &cap) const noexcept {
        this->slice3_boundary_check(file, start, end, cap);
        this->mut_slice(start, end, cap);
    }

    inline void safe_mut_slice(const char *file, const __jule_Int &start,
                               const __jule_Int &end) const noexcept {
        this->slice_boundary_check(file, start, end);
        this->mut_slice(start, end);
    }

    inline void safe_mut_slice(const char *file,
                               const __jule_Int &start) const noexcept {
        this->safe_mut_slice(file, start, this->len());
    }

    inline void safe_mut_slice(const char *file) const noexcept {
        return this->safe_mut_slice(file, 0, this->len());
    }

    inline __jule_Slice<Item> slice(const __jule_Int &start,
                                    const __jule_Int &end,
                                    const __jule_Int &cap) const noexcept {
        __jule_Slice<Item> slice;
        slice.data = this->data;
        slice._slice = this->_slice + start;
        slice._len = end - start;
        slice._cap = cap - start;
        return slice;
    }

    inline __jule_Slice<Item> slice(const __jule_Int &start,
                                    const __jule_Int &end) const noexcept {
        __jule_Slice<Item> slice;
        slice.data = this->data;
        slice._slice = this->_slice + start;
        slice._len = end - start;
        slice._cap = this->_cap - start;
        return slice;
    }

    inline __jule_Slice<Item> slice(const __jule_Int &start) const noexcept {
        return this->slice(start, this->len());
    }

    inline __jule_Slice<Item> slice(void) const noexcept {
        return this->slice(0, this->len());
    }

    inline __jule_Slice<Item> safe_slice(const char *file,
                                         const __jule_Int &start,
                                         const __jule_Int &end,
                                         const __jule_Int &cap) const noexcept {
        this->slice3_boundary_check(file, start, end, cap);
        return this->slice(start, end, cap);
    }

    inline __jule_Slice<Item> safe_slice(const char *file,
                                         const __jule_Int &start,
                                         const __jule_Int &end) const noexcept {
        this->slice_boundary_check(file, start, end);
        return this->slice(start, end);
    }

    inline __jule_Slice<Item>
    safe_slice(const char *file, const __jule_Int &start) const noexcept {
        return this->safe_slice(file, start, this->len());
    }

    inline __jule_Slice<Item> safe_slice(const char *file) const noexcept {
        return this->safe_slice(file, 0, this->len());
    }

    constexpr __jule_Int len(void) const noexcept { return this->_len; }

    constexpr __jule_Int cap(void) const noexcept { return this->_cap; }

    inline __jule_Bool empty(void) const noexcept {
        return !this->_slice || this->_len == 0 || this->_cap == 0;
    }

    // If capacity is not enough for newItems, allocates new slice and assigns
    // to itself. Length will not be changed.
    void alloc_for_append(const __jule_Int newItems) noexcept {
        if (this->_cap - this->_len >= newItems) {
            return;
        }
        __jule_Slice<Item> _new;
        // Jule runtime may allocate the new memory with a different capacity,
        // and initialize default values differently. So we have to allocate
        // memory with the exact size, because we do not know how to initialize
        // unused sections like Jule runtime.
        _new.alloc_new(this->_len, this->_len + newItems);
        (void)std::move(this->_slice, this->_slice + this->_len, _new._slice);
        this->dealloc();
        this->__get_copy(_new);
    }

    // Push item to last without allocation checks.
    inline void __push(const Item &item) noexcept {
        this->_slice[this->_len++] = item;
    }

    inline void fill(const Item &item) noexcept {
        std::fill(this->begin(), this->end(), item);
    }

    inline void push(const Item &item) {
        if (this->_cap - this->_len >= 1) {
            this->__push(item);
            return;
        }
        // Copy item before reallocation in case it aliases this slice
        // (use-after-free). See issue #190.
        Item copy = item;
        this->alloc_for_append(1);
        this->_slice[this->_len++] = std::move(copy);
    }

    // Common template for mutable appendation.
    template <typename Items> void append(const Items &items) noexcept {
        if (items._len == 0) {
            return;
        }
        if (this->_cap - this->_len >= items._len) {
            (void)std::copy(items._slice, items._slice + items._len,
                            this->_slice + this->_len);
            this->_len += items._len;
            return;
        }
        __jule_Slice<Item> _new;
        // Jule runtime may allocate the new memory with a different capacity,
        // and initialize default values differently. So we have to allocate
        // memory with the exact size, because we do not know how to initialize
        // unused sections like Jule runtime.
        _new.alloc_new(this->_len + items._len, this->_len + items._len);
        // Copy items before moving or deallocating this slice in case items
        // aliases this->_slice (use-after-free). See issue #190.
        (void)std::copy(items._slice, items._slice + items._len,
                        _new._slice + this->_len);
        (void)std::move(this->_slice, this->_slice + this->_len, _new._slice);
        this->dealloc();
        this->__get_copy(_new);
    }

    constexpr __jule_Bool operator==(const std::nullptr_t) const noexcept {
        return !this->_slice;
    }

    constexpr __jule_Bool operator!=(const std::nullptr_t) const noexcept {
        return !this->operator==(nullptr);
    }

    inline Item &at(const __jule_Int &index) const noexcept {
        return this->_slice[index];
    }

    inline Item &safe_at(const char *file,
                         const __jule_Int &index) const noexcept {
        this->boundary_check(file, index);
        return this->_slice[index];
    }

    inline Item &operator[](const __jule_Int &index) const noexcept {
        return this->at(index);
    }

    __jule_Slice<Item> &operator=(const __jule_Slice<Item> &src) noexcept {
        // Assignment to itself.
        if (this->data.alloc == src.data.alloc &&
            this->data.ref == src.data.ref) {
            this->_len = src._len;
            this->_cap = src._cap;
            this->_slice = src._slice;
            return *this;
        }
        this->dealloc();
        this->__get_copy(src);
        return *this;
    }

    __jule_Slice<Item> &operator=(__jule_Slice<Item> &&src) noexcept {
        this->dealloc();
        this->__get_copy(src);
        return *this;
    }

    inline __jule_Slice<Item> &operator=(const std::nullptr_t) noexcept {
        this->dealloc();
        return *this;
    }

    inline void must_ok(const char *file) const noexcept {
        if (this->operator==(nullptr)) {
            if (file != nullptr) {
                __jule_String error = __JULE_ERROR__INVALID_MEMORY
                    "\nruntime: slice is nil\nfile: ";
                error += file;
                __jule_panicString(error);
            } else {
                __jule_panicString(__JULE_ERROR__INVALID_MEMORY
                                   "\nruntime: slice is nil");
            }
        }
    }

    inline void boundary_check(const char *file,
                               const __jule_Int &index) const noexcept {
#ifndef __JULE_DISABLE__SAFETY
        this->must_ok(file);
        if (this->empty() || index < 0 || this->len() <= index) {
            __jule_String error;
            __JULE_WRITE_ERROR_INDEX_OUT_OF_RANGE(error, index, this->len());
            error += "\nruntime: slice indexing with out of range index";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
    }

    inline void slice_boundary_check(const char *file, const __jule_Int &start,
                                     const __jule_Int &end) const noexcept {
#ifndef __JULE_DISABLE__SAFETY
        if (start != 0 && end != 0) {
            this->must_ok(file);
        }
        if (start < 0 || end < 0 || start > end || end > this->_cap) {
            __jule_String error;
            __JULE_WRITE_ERROR_SLICING_INDEX_OUT_OF_RANGE(
                error, start, end, this->cap(), "capacity");
            error += "\nruntime: slice slicing with out of range indexes";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
    }

    inline void slice3_boundary_check(const char *file, const __jule_Int &start,
                                      const __jule_Int &end,
                                      const __jule_Int &cap) const noexcept {
#ifndef __JULE_DISABLE__SAFETY
        if (start != 0 && end != 0) {
            this->must_ok(file);
        }
        if (start < 0 || end < 0 || cap < 0 || start > end ||
            end > this->_cap || end > cap || cap > this->_cap) {
            __jule_String error;
            __JULE_WRITE_ERROR_SLICING_INDEX_OUT_OF_RANGE3(
                error, start, end, cap, this->cap(), "capacity");
            error += "\nruntime: slice slicing with out of range indexes";
            error += "\nfile: ";
            error += file;
            __jule_panicString(error);
        }
#endif
    }
};

#endif // #ifndef __JULE_SLICE_HPP
