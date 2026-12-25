
// Formatting for the streams, on picolibc's double printf itself: vsnprintf
// may be another one (picolibc's default has no floating point, an Arduino
// core's own may lack %g).
struct __pico_buf {
  FILE __file_;
  char* __pos_;
  char* __end_;
};

inline int __pico_put(char __c, FILE* __f) {
  __pico_buf* __b = reinterpret_cast<__pico_buf*>(__f);
  if (__b->__pos_ != __b->__end_)
    *__b->__pos_++ = __c;
  return static_cast<unsigned char>(__c);
}

inline int __pico_fprintf(FILE* __f, const char* __format, ...) {
  va_list __va;
  va_start(__va, __format);
  int __res = ::__d_vfprintf(__f, __format, __va);
  va_end(__va);
  return __res;
}

inline int __pico_vsnprintf(char* __s, size_t __n, const char* __format, va_list __va) {
  __pico_buf __b = {FDEV_SETUP_STREAM(__pico_put, nullptr, nullptr, _FDEV_SETUP_WRITE), __s, __n ? __s + __n - 1 : __s};
  const char* __l = __builtin_strchr(__format, 'L');
  int __res;
  if (!__l) {
    __res = ::__d_vfprintf(&__b.__file_, __format, __va);
  } else {
    // picolibc is built without long double printf: print it as a double.
    // The format is one conversion, "%[flags][.*]L<c>" or "%.0Lf".
    char __f[16];
    size_t __i = __l - __format;
    __builtin_memcpy(__f, __format, __i);
    __builtin_strcpy(__f + __i, __l + 1);
    if (__builtin_strchr(__f, '*')) {
      int __prec = va_arg(__va, int);
      __res = __pico_fprintf(&__b.__file_, __f, __prec, static_cast<double>(va_arg(__va, long double)));
    } else {
      __res = __pico_fprintf(&__b.__file_, __f, static_cast<double>(va_arg(__va, long double)));
    }
  }
  if (__n)
    *__b.__pos_ = '\0';
  return __res;
}

inline int __pico_vasprintf(char** __s, const char* __format, va_list __va) {
  va_list __copy;
  va_copy(__copy, __va);
  int __res = __pico_vsnprintf(nullptr, 0, __format, __copy);
  va_end(__copy);
  if (__res < 0 || !(*__s = static_cast<char*>(::malloc(__res + 1))))
    return -1;
  return __pico_vsnprintf(*__s, __res + 1, __format, __va);
}

_LIBCPP_HIDE_FROM_ABI inline _LIBCPP_ATTRIBUTE_FORMAT(__printf__, 4, 5) int __snprintf(
    char* __s, size_t __n, __locale_t, const char* __format, ...) {
  va_list __va;
  va_start(__va, __format);
  int __res = __pico_vsnprintf(__s, __n, __format, __va);
  va_end(__va);
  return __res;
}

_LIBCPP_HIDE_FROM_ABI inline _LIBCPP_ATTRIBUTE_FORMAT(__printf__, 3, 4) int __asprintf(
    char** __s, __locale_t, const char* __format, ...) {
  va_list __va;
  va_start(__va, __format);
  int __res = __pico_vasprintf(__s, __format, __va);
  va_end(__va);
  return __res;
}

