#pragma once
#include <wchar.h>
#include "arr.hpp"

namespace lib {

	/// A wide string pointer with CoTaskMemAlloc() and CoTaskMemFree().
	class CoStr final {
	public:
		~CoStr();
		constexpr CoStr()                  : _ptr{nullptr} { }
		constexpr explicit CoStr(WCHAR *p) : _ptr{p} { }

		constexpr CoStr(CoStr &&other) : _ptr{other._ptr} { other._ptr = nullptr; }
		CoStr& operator=(CoStr &&other);

		[[nodiscard]] size_t len() const                                 { return lstrlenW(_ptr); }
		[[nodiscard]] constexpr const WCHAR* ptr() const                 { return _ptr; }
		[[nodiscard]] constexpr const WCHAR& operator[](int index) const { return _ptr[index]; }
		[[nodiscard]] constexpr WCHAR** pptr()                           { return &_ptr; }
		CoStr& alloc(const WCHAR *s);
	private:
		WCHAR *_ptr;
	};

	class StrVw;

	/// A wide char string.
	class Str final {
	public:
		~Str();
		constexpr Str()                           : _heap{false} { for (size_t i = 0; i < _arr.SZ; ++i) _arr[i] = 0; }
		Str(const WCHAR *s, size_t nChars = NPOS) : Str{} { insert(0, s, nChars); }
		Str(const CoStr &s)                       : Str{s.ptr()} { }
		Str(StrVw view);
		Str(Str &&other)                          : Str{} { operator=(move(other)); }
		Str(const Str &other)                     : Str{} { operator=(other); }

		Str& operator=(const WCHAR *s);
		Str& operator=(const CoStr &s) { return operator=(s.ptr()); }
		Str& operator=(StrVw view);
		Str& operator=(Str &&other);
		Str& operator=(const Str &other);

		[[nodiscard]] constexpr const WCHAR& operator[](size_t index) const { return ptr()[index]; }
		[[nodiscard]] constexpr WCHAR& operator[](size_t index)             { return ptr()[index]; }
		[[nodiscard]] constexpr const WCHAR& last() const                   { return operator[](len() - 1); }
		[[nodiscard]] constexpr WCHAR& last()                               { return operator[](len() - 1); }
		[[nodiscard]] constexpr const WCHAR* ptr() const                    { return _heap ? _vec.ptr() : _arr.ptr(); }
		[[nodiscard]] constexpr WCHAR* ptr()                                { return _heap ? _vec.ptr() : _arr.ptr(); }
		[[nodiscard]] constexpr size_t buf_cap() const                      { return _heap ? _vec.cap() : _arr.SZ; }
		[[nodiscard]] constexpr size_t buf_size() const                     { return _heap ? _vec.size() : _arr.SZ; }
		[[nodiscard]] constexpr bool is_empty() const                       { return !len() || !*ptr(); }
		[[nodiscard]] constexpr const WCHAR* begin() const                  { return ptr(); }
		[[nodiscard]] constexpr WCHAR* begin()                              { return ptr(); }
		[[nodiscard]] constexpr const WCHAR* end() const                    { return ptr() + len(); }
		[[nodiscard]] constexpr WCHAR* end()                                { return ptr() + len(); }
		[[nodiscard]] bool operator==(StrVw view) const;
		[[nodiscard]] bool eq_i(StrVw view) const;
		[[nodiscard]] int cmp(StrVw view) const;
		[[nodiscard]] int cmp_i(StrVw view) const;
		[[nodiscard]] bool operator<(StrVw view) const;
		[[nodiscard]] bool operator>(StrVw view) const;

		[[nodiscard]] constexpr size_t len() const {
			if (_heap) {
				return _vec.size() ? _vec.size() - 1 : 0;
			} else {
				for (size_t i = 0; i < _arr.SZ; ++i) {
					if (!_arr[i])
						return i;
				}
				return 0; // should never happen
			}
		}

		Str& append(WCHAR ch);
		Str& append(StrVw view);
		Str& buf_reserve(size_t n);
		Str& buf_resize(size_t n);
		Str& clear();
		void dbg() const;
		WCHAR extract(size_t index);
		[[nodiscard]] size_t find(WCHAR ch, size_t off = 0) const;
		[[nodiscard]] size_t find(StrVw view, size_t off = 0) const;
		[[nodiscard]] size_t find_i(WCHAR ch, size_t off = 0) const;
		[[nodiscard]] size_t find_i(StrVw view, size_t off = 0) const;
		[[nodiscard]] size_t rfind(WCHAR ch, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind(StrVw view, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind_i(WCHAR ch, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind_i(StrVw view, size_t rOff = NPOS) const;
		Str& insert(size_t index, const WCHAR *s, size_t nChars = NPOS);
		Str& insert(size_t index, StrVw view);
		Str& remove_diacritics();
		Str& to_lower();
		Str& to_upper();
		[[nodiscard]] Vec<Str> split(StrVw delim, size_t maxSubstrs = NPOS) const;
		[[nodiscard]] Vec<Str> split_lines() const;
		[[nodiscard]] Str substr(size_t off, size_t nChars = NPOS) const;
		[[nodiscard]] size_t to_sizet() const;
		[[nodiscard]] UINT to_uint() const;
		[[nodiscard]] int to_int() const;
		[[nodiscard]] Vec<BYTE> to_utf8_blob(bool writeBom = false) const;
		Str& trim_left(WCHAR ch);
		Str& trim_left(StrVw anyCharsToTrim);
		Str& trim_right(WCHAR ch);
		Str& trim_right(StrVw anyCharsToTrim);
		Str& trim_spaces();
		Str& truncate(size_t newLen = NPOS);

		template<typename ...Args> [[nodiscard]] bool starts_with(Args &&...prefixes) const   { return (_starts_with_one(fwd<Args>(prefixes), false) || ...); }
		template<typename ...Args> [[nodiscard]] bool starts_with_i(Args &&...prefixes) const { return (_starts_with_one(fwd<Args>(prefixes), true) || ...); }
		template<typename ...Args> [[nodiscard]] bool ends_with(Args &&...suffixes) const     { return (_ends_with_one(fwd<Args>(suffixes), false) || ...); }
		template<typename ...Args> [[nodiscard]] bool ends_with_i(Args &&...suffixes) const   { return (_ends_with_one(fwd<Args>(suffixes), true) || ...); }

	private:
		constexpr void _init_heap() { _heap = true; new (&_vec) Vec<WCHAR>{}; }
		[[nodiscard]] bool _starts_with_one(StrVw prefix, bool caseInsens) const;
		[[nodiscard]] bool _ends_with_one(StrVw suffix, bool caseInsens) const;

		bool _heap;
		union {
			Arr<WCHAR, 12> _arr;
			Vec<WCHAR> _vec;
		};
	};

	/// A non-owning, read-only view over a Str.
	class StrVw final {
	public:
		StrVw(const WCHAR *s)         : _ptr{s}, _len{static_cast<size_t>(lstrlenW(s))} { }
		StrVw(const CoStr &s)         : _ptr{s.ptr()}, _len{s.len()} { }
		constexpr StrVw(const Str &s) : _ptr{s.ptr()}, _len{s.len()} { }

		[[nodiscard]] constexpr WCHAR operator[](size_t index) const { return _ptr[index]; }
		[[nodiscard]] constexpr const WCHAR& last() const            { return _ptr[_len - 1]; }
		[[nodiscard]] constexpr const WCHAR* ptr() const             { return _ptr; }
		[[nodiscard]] constexpr size_t len() const                   { return _len; }
		[[nodiscard]] constexpr bool is_empty() const                { return !len() || !*ptr(); }
		[[nodiscard]] constexpr const WCHAR* begin() const           { return ptr(); }
		[[nodiscard]] constexpr const WCHAR* end() const             { return ptr() + len(); }
		[[nodiscard]] bool operator==(StrVw other) const             { return !cmp(other); }
		[[nodiscard]] bool eq_i(StrVw other) const                   { return !cmp_i(other); }
		[[nodiscard]] int cmp(StrVw other) const                     { return lstrcmpW(ptr(), other.ptr()); }
		[[nodiscard]] int cmp_i(StrVw other) const                   { return lstrcmpiW(ptr(), other.ptr()); }
		[[nodiscard]] bool operator<(StrVw other) const              { return cmp(other) < 0; }
		[[nodiscard]] bool operator>(StrVw other) const              { return cmp(other) > 0; }

		void dbg() const;
		[[nodiscard]] size_t find(WCHAR ch, size_t off = 0) const;
		[[nodiscard]] size_t find(StrVw view, size_t off = 0) const;
		[[nodiscard]] size_t find_i(WCHAR ch, size_t off = 0) const;
		[[nodiscard]] size_t find_i(StrVw view, size_t off = 0) const;
		[[nodiscard]] size_t rfind(WCHAR ch, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind(StrVw view, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind_i(WCHAR ch, size_t rOff = NPOS) const;
		[[nodiscard]] size_t rfind_i(StrVw view, size_t rOff = NPOS) const;
		[[nodiscard]] Vec<Str> split(StrVw delim, size_t maxSubstrs = NPOS) const;
		[[nodiscard]] Vec<Str> split_lines() const;
		[[nodiscard]] Str substr(size_t off, size_t nChars = NPOS) const { return Str{ptr() + off, min(nChars, len() - off)}; }
		[[nodiscard]] size_t to_sizet() const;
		[[nodiscard]] UINT to_uint() const;
		[[nodiscard]] int to_int() const;
		[[nodiscard]] Vec<BYTE> to_utf8_blob(bool writeBom = false) const;

		template<typename ...Args> [[nodiscard]] bool starts_with(Args &&...prefixes) const   { return (_starts_with_one(fwd<Args>(prefixes), false) || ...); }
		template<typename ...Args> [[nodiscard]] bool starts_with_i(Args &&...prefixes) const { return (_starts_with_one(fwd<Args>(prefixes), true) || ...); }
		template<typename ...Args> [[nodiscard]] bool ends_with(Args &&...suffixes) const     { return (_ends_with_one(fwd<Args>(suffixes), false) || ...); }
		template<typename ...Args> [[nodiscard]] bool ends_with_i(Args &&...suffixes) const   { return (_ends_with_one(fwd<Args>(suffixes), true) || ...); }

	private:
		[[nodiscard]] bool _starts_with_one(StrVw prefix, bool caseInsens) const;
		[[nodiscard]] bool _ends_with_one(StrVw suffix, bool caseInsens) const;

		const WCHAR *_ptr;
		size_t _len;
	};

}

namespace lib {

	/// A result type, which may contain an success value or a Str error.
	template<typename T>
	class Res final {
	public:
		[[nodiscard]] constexpr bool is_ok() const         { return _var.cur() == 0; }
		[[nodiscard]] constexpr bool is_err() const        { return !is_ok(); }
		[[nodiscard]] constexpr operator bool() const      { return is_ok(); }
		[[nodiscard]] constexpr const T& ok_ref() const    { return _var.a_ref(); }
		[[nodiscard]] constexpr T& ok_ref()                { return _var.a_ref(); }
		[[nodiscard]] constexpr const Str& err_ref() const { return _var.b_ref(); }
		[[nodiscard]] constexpr Str& err_ref()             { return _var.b_ref(); }
		[[nodiscard]] T ok_move()                          { return _var.a_move(); }
		[[nodiscard]] Str err_move()                       { return _var.b_move(); }

		/// Lambda signature:
		/// `[](const T&) -> U { }`
		template<typename U, typename F>
		[[nodiscard]] Res<U> map_ref(F &&fun) const {
			return is_ok() ? make_ok<U>( move(fun(ok_ref())) ) : map_err<U>();
		}
		/// Lambda signature:
		/// `[](T&&) -> U { }`
		template<typename U, typename F>
		[[nodiscard]] Res<U> map_move(F &&fun) {
			return is_ok() ? make_ok<U>( move(fun(ok_move())) ) : map_err<U>();
		}
		template<typename U>
		[[nodiscard]] Res<U> map_err() {
			return make_err<U>(err_move());
		}

	private:
		Res(Var2<T, Str> &&var) : _var{move(var)} { }

		template<typename T, typename ...Args> friend Res<T> make_ok(Args &&...args);
		template<typename T> friend Res<T> make_err(Str &&err);
		template<typename T> friend Res<T> make_err(StrVw err);
		template<typename T> friend Res<T> make_err(const WCHAR *err);

		Var2<T, Str> _var;
	};

	/// Constructs a Res with a success value.
	template<typename T, typename ...Args>
	[[nodiscard]] Res<T> make_ok(Args &&...args) {
		return Res{var::make_2a<T, Str>(fwd<Args>(args)...)};
	}
	/// Constructs a Res with a Str error value.
	template<typename T>
	[[nodiscard]] Res<T> make_err(Str &&err) {
		return Res{var::make_2b<T, Str>(move(err))};
	}
	/// Constructs a Res with a Str error value.
	template<typename T>
	[[nodiscard]] Res<T> make_err(StrVw err) {
		return Res{var::make_2b<T, Str>(err)};
	}
	/// Constructs a Res with a Str error value.
	template<typename T>
	[[nodiscard]] Res<T> make_err(const WCHAR *err) {
		return Res{var::make_2b<T, Str>(err)};
	}

	/// A result type, which may contain an success value or a Str error.
	template<>
	class Res<void> final {
	public:
		[[nodiscard]] constexpr bool is_ok() const         { return _ok; }
		[[nodiscard]] constexpr bool is_err() const        { return !is_ok(); }
		[[nodiscard]] constexpr operator bool() const      { return is_ok(); }
		[[nodiscard]] constexpr const Str& err_ref() const { return _err; }
		[[nodiscard]] constexpr Str& err_ref()             { return _err; }
		[[nodiscard]] Str err_move()                       { return move(_err); }

		template<typename U>
		[[nodiscard]] Res<U> map_err() {
			return make_err<U>(err_move());
		}

	private:
		Res(bool ok, Str err) : _ok{ok}, _err{move(err)} { }

		template<typename T, typename ...Args> friend Res<T> make_ok(Args &&...args);
		template<typename T> friend Res<T> make_err(Str &&err);
		template<typename T> friend Res<T> make_err(StrVw err);
		template<typename T> friend Res<T> make_err(const WCHAR *err);

		bool _ok;
		Str _err;
	};

	/// Constructs a Res with a success value.
	template<>
	[[nodiscard]] inline Res<void> make_ok() {
		return Res<void>{true, {}};
	}
	/// Constructs a Res with a Str error value.
	template<>
	[[nodiscard]] inline Res<void> make_err(Str &&err) {
		return Res<void>{false, move(err)};
	}
	/// Constructs a Res with a Str error value.
	template<>
	[[nodiscard]] inline Res<void> make_err(StrVw err) {
		return Res<void>{false, err};
	}
	/// Constructs a Res with a Str error value.
	template<>
	[[nodiscard]] inline Res<void> make_err(const WCHAR *err) {
		return Res<void>{false, err};
	}

}

namespace _lib_internal {
	constexpr [[nodiscard]] decltype(auto) fmt_arg(lib::Str &&s)      { return s.ptr(); }
	constexpr [[nodiscard]] decltype(auto) fmt_arg(const lib::Str &s) { return s.ptr(); }
	constexpr [[nodiscard]] decltype(auto) fmt_arg(lib::Str &s)       { return s.ptr(); }
	constexpr [[nodiscard]] decltype(auto) fmt_arg(lib::StrVw view)   { return view.ptr(); }

	template<typename T>
	constexpr [[nodiscard]] decltype(auto) fmt_arg(T &&arg) { return lib::fwd<T>(arg); }
}

/// String utilities.
namespace lib::str {

	template<typename ...Args>
	[[nodiscard]] Str fmt(StrVw format, Args &&...args) {
		int nChars = swprintf(nullptr, 0, format.ptr(),
			_lib_internal::fmt_arg(fwd<Args>(args))...); // won't include terminating null
		Str buf{};
		buf.buf_resize(nChars + 1); // alloc receiving buffer
		swprintf(buf.ptr(), buf.buf_size(), format.ptr(), _lib_internal::fmt_arg(fwd<Args>(args))...);
		return buf;
	}

	[[nodiscard]] Str fmt_bytes(ULONGLONG numBytes);
	[[nodiscard]] Str fmt_err(DWORD codeOrHr, bool hexPrefix = false);

	enum class Time { ymd, ymd_w, ymd_hm, ymd_hms, ymd_hmsm, hm, hms, hmsm, sm };
	[[nodiscard]] Str fmt_time(const FILETIME &ft, Time format);
	[[nodiscard]] Str fmt_time(const SYSTEMTIME &st, Time format);

	[[nodiscard]] Res<Str> parse(VecVw<BYTE> src);
	[[nodiscard]] Str parse(size_t n);
	[[nodiscard]] Str parse(UINT n);
	[[nodiscard]] Str parse(int n);
	[[nodiscard]] Str to_wide(const char *s);

}

lib::Str operator+(lib::StrVw a, lib::StrVw b);
