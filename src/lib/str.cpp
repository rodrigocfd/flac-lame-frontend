#include "str.hpp"
#include <combaseapi.h>
using namespace lib;

CoStr::~CoStr() {
	if (_ptr) {
		CoTaskMemFree(_ptr);
		_ptr = nullptr;
	}
}

CoStr& CoStr::operator=(CoStr &&other) {
	this->~CoStr();
	swap(_ptr, other._ptr);
	return *this;
}

CoStr& CoStr::alloc(const WCHAR *s) {
	this->~CoStr();
	_ptr = reinterpret_cast<WCHAR*>(CoTaskMemAlloc(sizeof(WCHAR) * (lstrlenW(s) + 1)));
	if (!_ptr) [[unlikely]] {
		MessageBoxW(nullptr, L"Failed to allocate CoTaskMemAlloc.", L"CoTaskMemAlloc fail", MB_ICONERROR);
	}
	lstrcpyW(_ptr, s);
	return *this;
}


Str::~Str() {
	if (_heap)
		_vec.~Vec();
}

Str::Str(StrVw view)
	: Str{}
{
	operator=(view);
}

Str& Str::operator=(const WCHAR *s) {
	return operator=(StrVw{s});
}

Str& Str::operator=(StrVw view) {
	clear();
	buf_resize(view.len() + 1);
	memcpy(ptr(), view.ptr(), view.len() * sizeof(WCHAR));
	return *this;
}

Str& Str::operator=(Str &&other) {
	if (_heap) {
		if (other._heap) {
			_vec = move(other._vec);
			other._heap = false;
		} else { // their stack into our heap
			operator=(other._arr.ptr());
			other.clear();
		}
	} else {
		if (other._heap) {
			if (other.len() + 1 > _arr.SZ) { // going from stack to heap
				_init_heap();
				_vec = move(other._vec);
			} else { // their heap into our stack
				clear();
				memcpy(_arr.ptr(), other._vec.ptr(), (other._vec.size() - 1) * sizeof(WCHAR));
				other._vec.~Vec();
			}
			other._heap = false;
		} else { // their stack into our stack
			_arr = other._arr;
			other.clear();
		}
	}
	return *this;
}

Str& Str::operator=(const Str &other) {
	if (_heap) {
		buf_resize(other.len() + 1);
		memcpy(_vec.ptr(), other.ptr(), other.len() * sizeof(WCHAR));
	} else {
		if (other.len() + 1 > _arr.SZ) { // going from stack to heap
			_init_heap();
			_vec.resize(other.len() + 1, L'\0');
			memcpy(_vec.ptr(), other.ptr(), other.len() * sizeof(WCHAR));
		} else { // into our stack
			_arr.set_all(L'\0');
			memcpy(_arr.ptr(), other.ptr(), other.len() * sizeof(WCHAR));
		}
	}
	return *this;
}

bool Str::operator==(StrVw view) const {
	return !cmp(view);
}

bool Str::eq_i(StrVw view) const {
	return !cmp_i(view);
}

int Str::cmp(StrVw view) const {
	return lstrcmpW(ptr(), view.ptr());
}

int Str::cmp_i(StrVw view) const {
	return lstrcmpiW(ptr(), view.ptr());
}

bool Str::operator<(StrVw view) const {
	return cmp(view) < 0;
}

bool Str::operator>(StrVw view) const {
	return cmp(view) > 0;
}

Str& Str::append(WCHAR ch) {
	WCHAR buf[2]{};
	buf[0] = ch;
	return append(buf);
}

Str& Str::append(StrVw view) {
	return insert(NPOS, view.ptr(), view.len());
}

Str& Str::buf_reserve(size_t n) {
	if (_heap) {
		_vec.reserve(n);
	} else {
		if (n > _arr.SZ) { // going from stack to heap
			size_t curLen = len();
			buf_resize(n);
			_vec.resize(curLen ? curLen + 1 : 0, L'\0');
		}
	}
	return *this;
}

Str& Str::buf_resize(size_t n) {
	if (_heap) {
		if (n < _vec.size()) { // shrinking
			for (size_t i = n; i < _vec.size(); ++i)
				_vec[i] = L'\0'; // guaranteed zeroed buffer
		}
		_vec.resize(n, L'\0');
		if (n)
			_vec.last() = L'\0'; // terminating null
	} else {
		if (n > _arr.SZ) { // going from stack to heap
			auto tmp{_arr};
			_init_heap();
			_vec.resize(n, L'\0');
			memcpy(_vec.ptr(), tmp.ptr(), tmp.SZ * sizeof(WCHAR));
		} else {
			for (size_t i = n; i < _arr.SZ; ++i)
				_arr[i] = L'\0'; // guaranteed zero buffer
		}
	}
	return *this;
}

Str& Str::clear() {
	if (_heap) {
		_vec.clear();
	} else {
		_arr.set_all(L'\0');
	}
	return *this;
}

void Str::dbg() const {
	StrVw{*this}.dbg();
}

WCHAR Str::extract(size_t index) {
	if (is_empty() || index >= len())
		return L'\0';

	WCHAR ch = operator[](index);
	memmove(ptr() + index, ptr() + index + 1, (len() - index) * sizeof(WCHAR));
	buf_resize(buf_size() - 1);
	return ch;
}

size_t Str::find(WCHAR ch, size_t off) const {
	return StrVw{*this}.find(ch, off);
}

size_t Str::find(StrVw view, size_t off) const {
	return StrVw{*this}.find(view, off);
}

size_t Str::find_i(WCHAR ch, size_t off) const {
	return StrVw{*this}.find_i(ch, off);
}

size_t Str::find_i(StrVw view, size_t off) const {
	return StrVw{*this}.find_i(view, off);
}

size_t Str::rfind(WCHAR ch, size_t rOff) const {
	return StrVw{*this}.rfind(ch, rOff);
}

size_t Str::rfind(StrVw view, size_t rOff) const {
	return StrVw{*this}.rfind(view, rOff);
}

size_t Str::rfind_i(WCHAR ch, size_t rOff) const {
	return StrVw{*this}.rfind_i(ch, rOff);
}

size_t Str::rfind_i(StrVw view, size_t rOff) const {
	return StrVw{*this}.rfind_i(view, rOff);
}

Str& Str::insert(size_t index, const WCHAR *s, size_t nChars) {
	size_t oldLen = len();
	if (index > oldLen)
		index = oldLen;

	if (nChars) {
		if (nChars == NPOS)
			nChars = lstrlenW(s);

		if (is_empty()) {
			buf_resize(nChars + 1);
		} else {
			buf_resize(oldLen + nChars + 1);
			memmove(ptr() + index + nChars, ptr() + index, (oldLen + 1 - index) * sizeof(WCHAR));
		}
		memcpy(ptr() + index, s, nChars * sizeof(WCHAR));
	}
	return *this;
}

Str& Str::insert(size_t index, StrVw view) {
	return insert(index, view.ptr(), view.len());
}

Str& Str::remove_diacritics() {
	// Note: MSVC only understands diacritics properly if the UTF-8 file has a BOM.
	const WCHAR *diacritics   = L"ÁáÀàÃãÂâÄäÉéÈèÊêËëÍíÌìÎîÏïÓóÒòÕõÔôÖöÚúÙùÛûÜüÇçÅåÐðÑñØøÝýÿ";
	const WCHAR *replacements = L"AaAaAaAaAaEeEeEeEeIiIiIiIiOoOoOoOoOoUuUuUuUuCcAaDdNnOoYyy";

	for (auto &&ch : *this) {
		const WCHAR *pDiac = diacritics;
		const WCHAR *pRepl = replacements;
		while (*pDiac) {
			if (ch == *pDiac)
				ch = *pRepl; // in-place replacement
			++pDiac;
			++pRepl;
		}
	}
	return *this;
}

Str& Str::to_lower() {
	if (!is_empty())
		CharLowerW(ptr());
	return *this;
}

Str& Str::to_upper() {
	if (!is_empty())
		CharUpperW(ptr());
	return *this;
}

Vec<Str> Str::split(StrVw delim, size_t maxSubstrs) const {
	return StrVw{*this}.split(delim, maxSubstrs);
}

Vec<Str> Str::split_lines() const {
	return StrVw{*this}.split_lines();
}

Str Str::substr(size_t off, size_t nChars) const {
	return StrVw{*this}.substr(off, nChars);
}

size_t Str::to_sizet() const {
	return StrVw{*this}.to_sizet();
}

UINT Str::to_uint() const {
	return StrVw{*this}.to_uint();
}

int Str::to_int() const {
	return StrVw{*this}.to_int();
}

Vec<BYTE> Str::to_utf8_blob(bool writeBom) const {
	return StrVw{*this}.to_utf8_blob(writeBom);
}

Str& Str::trim_left(WCHAR ch) {
	WCHAR charBuf[2]{};
	charBuf[0] = ch;
	return trim_left(charBuf);
}

Str& Str::trim_left(StrVw anyCharsToTrim) {
	size_t offset = 0;
	for (auto &&ch : *this) {
		bool foundChar = false;
		for (size_t c = 0; c < anyCharsToTrim.len(); ++c) {
			if (ch == anyCharsToTrim[c]) {
				++offset;
				foundChar = true;
				break;
			}
		}
		if (!foundChar)
			break;
	}
	memmove(ptr(), ptr() + offset, (len() - offset) * sizeof(WCHAR)); // move chars back
	return truncate(len() - offset);
}

Str& Str::trim_right(WCHAR ch) {
	WCHAR charBuf[2]{};
	charBuf[0] = ch;
	return trim_right(charBuf);
}

Str& Str::trim_right(StrVw anyCharsToTrim) {
	size_t lastIdx = len();
	for (size_t i = len(); i-- > 0; ) {
		bool foundChar = false;
		for (size_t c = 0; c < anyCharsToTrim.len(); ++c) {
			if (operator[](i) == anyCharsToTrim[c]) {
				lastIdx = i;
				foundChar = true;
				break;
			}
		}
		if (!foundChar)
			break;
	}
	truncate(lastIdx);
	return *this;
}

Str& Str::trim_spaces() {
	StrVw spaces = L" \f\n\r\t\v"; // https://en.cppreference.com/w/cpp/string/byte/isspace.html
	return trim_left(spaces).trim_right(spaces);
}

Str& Str::truncate(size_t newLen) {
	if (newLen == NPOS)
		newLen = lstrlenW(ptr());
	if (newLen < len()) {
		buf_resize(newLen + 1); // back buffer has room for terminating null
		operator[](newLen) = L'\0';
	}
	return *this;
}

bool Str::_starts_with_one(StrVw prefix, bool caseInsens) const {
	return caseInsens ? StrVw{*this}.starts_with_i(prefix)
		: StrVw{*this}.starts_with(prefix);
}

bool Str::_ends_with_one(StrVw suffix, bool caseInsens) const {
	return caseInsens ? StrVw{*this}.ends_with_i(suffix)
		: StrVw{*this}.ends_with(suffix);
}


void StrVw::dbg() const {
#ifdef _DEBUG
	OutputDebugStringW(ptr());
	OutputDebugStringW(L"\n");
#endif
}

static [[nodiscard]] WCHAR upper_ch(WCHAR ch) {
	return static_cast<WCHAR>(
		reinterpret_cast<ULONG_PTR>(CharUpperW(reinterpret_cast<LPWSTR>(static_cast<ULONG_PTR>(ch)))));
}

static [[nodiscard]] bool contains_str(const WCHAR *pHaystack, const WCHAR *pNeedle, bool caseInsens) {
	for (;;) {
		if (!*pNeedle)
			return true;
		if (!*pHaystack || (caseInsens ? upper_ch(*pHaystack) != upper_ch(*pNeedle) : *pHaystack != *pNeedle))
			return false;
		++pHaystack;
		++pNeedle;
	}
}

size_t StrVw::find(WCHAR ch, size_t off) const {
	for (size_t i = min(off, len()); i < len(); ++i) {
		if (operator[](i) == ch)
			return i;
	}
	return NPOS;
}

size_t StrVw::find(StrVw view, size_t off) const {
	for (size_t base = min(off, len()); base <= len() - view.len(); ++base) {
		if (contains_str(ptr() + base, view.ptr(), false))
			return base;
	}
	return NPOS;
}

size_t StrVw::find_i(WCHAR ch, size_t off) const {
	WCHAR upperCh = upper_ch(ch);
	for (size_t i = min(off, len()); i < len(); ++i) {
		if (upper_ch(operator[](i)) == upperCh)
			return i;
	}
	return NPOS;
}

size_t StrVw::find_i(StrVw view, size_t off) const {
	for (size_t base = min(off, len()); base <= len() - view.len(); ++base) {
		if (contains_str(ptr() + base, view.ptr(), true))
			return base;
	}
	return NPOS;
}

size_t StrVw::rfind(WCHAR ch, size_t rOff) const {
	for (size_t i = min(rOff, len()); i-- > 0; ) {
		if (operator[](i) == ch)
			return i;
	}
	return NPOS;
}

size_t StrVw::rfind(StrVw view, size_t rOff) const {
	if (len() >= view.len()) {
		for (size_t base = min(rOff, len()) - view.len() + 1; base-- > 0; ) {
			if (contains_str(ptr() + base, view.ptr(), false))
				return base;
		}
	}
	return NPOS;
}

size_t StrVw::rfind_i(WCHAR ch, size_t rOff) const {
	WCHAR upperCh = upper_ch(ch);
	for (size_t i = min(rOff, len()); i-- > 0; ) {
		if (upper_ch(operator[](i)) == upperCh)
			return i;
	}
	return NPOS;
}

size_t StrVw::rfind_i(StrVw view, size_t rOff) const {
	if (len() >= view.len()) {
		for (size_t base = min(rOff, len()) - view.len() + 1; base-- > 0; ) {
			if (contains_str(ptr() + base, view.ptr(), true))
				return base;
		}
	}
	return NPOS;
}

Vec<Str> StrVw::split(StrVw delim, size_t maxSubstrs) const {
	if (is_empty() || !maxSubstrs)
		return {};

	const size_t lenDelim = delim.len();
	if (!lenDelim)
		return make_vec<Str>(Str{*this}); // one single element

	size_t count = 1, iHead = 0;
	while (count < maxSubstrs) { // 1st pass counts the occurrences to prealloc; benchmarks proved it's about 2.7x faster
		iHead = find(delim, iHead);
		if (iHead == NPOS)
			break; // not found
		++count;
		iHead += lenDelim; // now points to 1st char after delimiter
	}

	Vec<Str> subs{};
	subs.reserve(count); // prealloc the number of substrings

	size_t iBase = iHead = 0;
	for (size_t i = 0; i < count - 1; ++i) { // 2nd pass will extract and append the substrings
		iHead = find(delim, iHead);
		if (iHead == NPOS)
			break; // not found
		subs.append(Str{ptr() + iBase, iHead - iBase});
		iHead += lenDelim; // now points to 1st char after delimiter
		iBase = iHead;
	}

	subs.append(Str{ptr() + iBase, len() - iBase}); // append the rest
	return subs;
}

Vec<Str> StrVw::split_lines() const {
	const WCHAR *lineBreak = nullptr; // default: unknown
	for (size_t i = 0; i < len(); ++i) { // guess linebreak
		if (operator[](i) == L'\r') {
			lineBreak = (operator[](i + 1) == L'\n') ? L"\r\n" : L"\r"; // report the first one
			break;
		} else if (operator[](i) == L'\n') {
			lineBreak = (operator[](i + 1) == L'\r') ? L"\n\r" : L"\n";
			break;
		}
	}

	return lineBreak ? split(lineBreak) : make_vec<Str>(*this); // if no linebreak, 1 single line
}

size_t StrVw::to_sizet() const {
	return wcstoull(ptr(), nullptr, 10);
}

UINT StrVw::to_uint() const {
	return wcstoul(ptr(), nullptr, 10);
}

int StrVw::to_int() const {
	return wcstol(ptr(), nullptr, 10);
}

Vec<BYTE> StrVw::to_utf8_blob(bool writeBom) const {
	Vec<BYTE> buf{};
	if (!is_empty()) {
		constexpr BYTE utf8bom[] = {0xef, 0xbb, 0xbf};
		const size_t szBom = writeBom ? ARRAYSIZE(utf8bom) : 0; // zero if we won't write the BOM

		const size_t neededLen = WideCharToMultiByte(CP_UTF8, 0,
			ptr(), static_cast<int>(len()), nullptr, 0, nullptr, 0);
		buf.resize(neededLen + szBom, 0x00);

		if (writeBom)
			memcpy(buf.ptr(), utf8bom, szBom);

		WideCharToMultiByte(CP_UTF8, 0, ptr(), static_cast<int>(len()),
			reinterpret_cast<char*>(buf.ptr() + szBom),
			static_cast<int>(neededLen), nullptr, nullptr);
	}
	return buf;
}

bool StrVw::_starts_with_one(StrVw prefix, bool caseInsens) const {
	return contains_str(ptr(), prefix.ptr(), caseInsens);
}

bool StrVw::_ends_with_one(StrVw suffix, bool caseInsens) const {
	return len() >= suffix.len()
		&& contains_str(ptr() + len() - suffix.len(), suffix.ptr(), caseInsens);
}


Str str::fmt_bytes(ULONGLONG numBytes) {
	const ULONGLONG KB = 1024;
	const ULONGLONG MB = 1024 * KB;
	const ULONGLONG GB = 1024 * MB;
	const ULONGLONG TB = 1024 * GB;
	const ULONGLONG PB = 1024 * TB;
	const ULONGLONG EB = 1024 * PB;

	if      (numBytes < KB) return fmt(L"%u bytes", numBytes);
	else if (numBytes < MB) return fmt(L"%.2f KB", static_cast<double>(numBytes) / KB);
	else if (numBytes < GB) return fmt(L"%.2f MB", static_cast<double>(numBytes) / MB);
	else if (numBytes < TB) return fmt(L"%.2f GB", static_cast<double>(numBytes) / GB);
	else if (numBytes < PB) return fmt(L"%.2f TB", static_cast<double>(numBytes) / TB);
	else if (numBytes < EB) return fmt(L"%.2f PB", static_cast<double>(numBytes) / PB);
	else                    return fmt(L"%.2f EB", static_cast<double>(numBytes) / EB);
}

Str str::fmt_err(DWORD codeOrHr, bool hexPrefix) {
	WCHAR *pBuf = nullptr;
	const DWORD nChars = FormatMessageW(
		FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		nullptr, codeOrHr, LANG_USER_DEFAULT, reinterpret_cast<WCHAR*>(&pBuf), 0, nullptr);
	if (!nChars) [[unlikely]] {
		return L"Unknown error.";
	}
	Str errMsg{pBuf};
	LocalFree(pBuf);
	errMsg.trim_right(L"\r\n");

	if (hexPrefix) {
		return (codeOrHr > 0xffff)
			? fmt(L"[0x%04x_%04x] %s", HIWORD(codeOrHr), LOWORD(codeOrHr), errMsg)
			: fmt(L"[0x%04x %u] %s", codeOrHr, codeOrHr, errMsg);
	}
	return errMsg;
}

Str str::fmt_time(const FILETIME &ft, Time format) {
	SYSTEMTIME st{};
	FileTimeToSystemTime(&ft, &st);
	return fmt_time(st, format);
}

Str str::fmt_time(const SYSTEMTIME &st, Time format) {
	constexpr const WCHAR* week[] = {L"Sun", L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat"};
	switch (format) {
	using enum Time;
		case ymd:       return fmt(L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
		case ymd_w:     return fmt(L"%04u-%02u-%02u %s", st.wYear, st.wMonth, st.wDay, week[st.wDayOfWeek]);
		case ymd_hm:    return fmt(L"%04u-%02u-%02u %02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
		case ymd_hms:   return fmt(L"%04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
		case ymd_hmsm:  return fmt(L"%04u-%02u-%02u %02u:%02u:%02u.%03u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
		case hm:        return fmt(L"%02u:%02u", st.wHour, st.wMinute);
		case hms:       return fmt(L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
		case hmsm:      return fmt(L"%02u:%02u:%02u.%03u", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
		case sm:        return fmt(L"%02u.%03u", st.wSecond, st.wMilliseconds);
		default:        return {}; // should never happen
	}
}

enum class Encoding { unknown, ansi, win_1252, utf8, utf16_be, utf16_le, utf32_be, utf32_le, scsu, bocu1 };

static [[nodiscard]] constexpr bool is_utf8(VecVw<BYTE> src) { // https://stackoverflow.com/a/1031773/6923555
	if (src.is_empty())
		return false;

	while (!src.is_empty() && src[0]) {
		if ( // ASCII; use src[0] <= 0x7f to allow ASCII control characters
			src[0] == 0x09 ||
			src[0] == 0x0a ||
			src[0] == 0x0d ||
			(0x20 <= src[0] && src[0] <= 0x7e)
		) {
			src = src.sub(1);
			continue;
		}

		if ( // non-overlong 2-byte
			(0xc2 <= src[0] && src[0] <= 0xdf) &&
			(0x80 <= src[1] && src[1] <= 0xbf)
		) {
			src = src.sub(2);
			continue;
		}

		if (( // excluding overlongs
			src[0] == 0xe0 &&
			(0xa0 <= src[1] && src[1] <= 0xbf) &&
			(0x80 <= src[2] && src[2] <= 0xbf)
		) || ( // straight 3-byte
			((0xe1 <= src[0] && src[0] <= 0xec) ||
				src[0] == 0xee ||
				src[0] == 0xef) &&
			(0x80 <= src[1] && src[1] <= 0xbf) &&
			(0x80 <= src[2] && src[2] <= 0xbf)
		) || ( // excluding surrogates
			src[0] == 0xed &&
			(0x80 <= src[1] && src[1] <= 0x9f) &&
			(0x80 <= src[2] && src[2] <= 0xbf)
		)) {
			src = src.sub(3);
			continue;
		}

		if (( // planes 1-3
			src[0] == 0xf0 &&
			(0x90 <= src[1] && src[1] <= 0xbf) &&
			(0x80 <= src[2] && src[2] <= 0xbf) &&
			(0x80 <= src[3] && src[3] <= 0xbf)
		) || ( // planes 4-15
			(0xf1 <= src[0] && src[0] <= 0xf3) &&
			(0x80 <= src[1] && src[1] <= 0xbf) &&
			(0x80 <= src[2] && src[2] <= 0xbf) &&
			(0x80 <= src[3] && src[3] <= 0xbf)
		) || ( // plane 16
			src[0] == 0xf4 &&
			(0x80 <= src[1] && src[1] <= 0x8f) &&
			(0x80 <= src[2] && src[2] <= 0xbf) &&
			(0x80 <= src[3] && src[3] <= 0xbf)
		)) {
			src = src.sub(4);
			continue;
		}

		return false;
	}
	return true;
}

static [[nodiscard]] constexpr Pair<Encoding, size_t> guess_encoding(VecVw<BYTE> src) {
	auto match = [src](VecVw<BYTE> bom) constexpr -> bool {
		return (src.size() >= bom.size())
			&& src.sub(0, bom.size()) == bom; // starts with
	};

	BYTE utf8[] = {0xef, 0xbb, 0xbf}; // UTF-8 BOM
	if (match(utf8))
		return Pair{Encoding::utf8, ARRAYSIZE(utf8)}; // BOM size in bytes

	BYTE utf16be[] = {0xfe, 0xff};
	if (match(utf16be))
		return Pair{Encoding::utf16_be, ARRAYSIZE(utf16be)};

	BYTE utf16le[] = {0xff, 0xfe};
	if (match(utf16le))
		return Pair{Encoding::utf16_le, ARRAYSIZE(utf16le)};

	BYTE utf32be[] = {0x00, 0x00, 0xfe, 0xff};
	if (match(utf32be))
		return Pair{Encoding::utf32_be, ARRAYSIZE(utf32be)};

	BYTE utf32le[] = {0xff, 0xfe, 0x00, 0x00};
	if (match(utf32le))
		return Pair{Encoding::utf32_le, ARRAYSIZE(utf32le)};

	BYTE scsu[] = {0x0e, 0xfe, 0xff};
	if (match(scsu))
		return Pair{Encoding::scsu, ARRAYSIZE(scsu)};

	BYTE bocu1[] = {0xfb, 0xee, 0x28};
	if (match(bocu1))
		return Pair{Encoding::bocu1, ARRAYSIZE(bocu1)};

	if (is_utf8(src))
		return Pair{Encoding::utf8, size_t{0}}; // UTF-8 without BOM

	bool hasNonAnsiChar = false;
	for (auto &&ch : src) {
		if (ch > 0x7f) {
			hasNonAnsiChar = true;
			break;
		}
	}

	return hasNonAnsiChar
		? Pair{Encoding::win_1252, size_t{0}} // by exclusion, not assertive
		: Pair{Encoding::ansi, size_t{0}};
}

static [[nodiscard]] Str parse_ansi(VecVw<BYTE> src) {
	Str ret{};
	if (!src.is_empty()) {
		ret.buf_resize(src.size());
		for (size_t i = 0; i < src.size(); ++i) {
			if (src[i] == 0x00) { // found terminating null
				ret.truncate(i - 1);
				return ret;
			}
			ret[i] = static_cast<WCHAR>(src[i]); // brute-force conversion
		}
	}
	return ret; // data didn't have a terminating null
}

static [[nodiscard]] Str parse_encoded(VecVw<BYTE> src, UINT codePage) {
	Str ret{};
	if (!src.is_empty()) {
		const int neededLen = MultiByteToWideChar(codePage, 0,
			reinterpret_cast<const char*>(src.ptr()), static_cast<int>(src.size()), nullptr, 0);
		ret.buf_resize(neededLen + 1);
		MultiByteToWideChar(codePage, 0, reinterpret_cast<const char*>(src.ptr()),
			static_cast<int>(src.size()), &ret[0], neededLen);
	}
	return ret;
}

static [[nodiscard]] Str parse_utf16(VecVw<BYTE> src, bool isLE) {
	VecVw<WORD> wsrc{reinterpret_cast<const WORD*>(src.ptr()), src.size() / 2}; // will discard an odd byte
	Str ret{};
	ret.buf_resize(wsrc.size() + 1); // room for terminating null
	for (size_t i = 0; i < wsrc.size(); ++i)
		ret[i] = isLE ? wsrc[i] : MAKEWORD(HIBYTE(wsrc[i]), LOBYTE(wsrc[i]));
	return ret;
}

Res<Str> str::parse(VecVw<BYTE> src) {
	if (src.is_empty())
		return make_ok<Str>();

	auto [enc, szBom] = guess_encoding(src);
	src = src.sub(szBom); // skip BOM, if any

	switch (enc) {
	using enum Encoding;
		case unknown:
		case ansi:     return make_ok<Str>(parse_ansi(src));
		case win_1252: return make_ok<Str>(parse_encoded(src, 1252));
		case utf8:     return make_ok<Str>(parse_encoded(src, CP_UTF8));
		case utf16_be: return make_ok<Str>(parse_utf16(src, false));
		case utf16_le: return make_ok<Str>(parse_utf16(src, true));
		case utf32_be: [[unlikely]] return make_err<Str>(L"UTF-32 big endian: NOT IMPLEMENTED");
		case utf32_le: [[unlikely]] return make_err<Str>(L"UTF-32 little endian: NOT IMPLEMENTED");
		case scsu:     [[unlikely]] return make_err<Str>(L"Standard compression scheme for Unicode: NOT IMPLEMENTED");
		case bocu1:    [[unlikely]] return make_err<Str>(L"Binary ordered compression for Unicode: NOT IMPLEMENTED");
		default:       [[unlikely]] return make_err<Str>(L"UNKNOWN ENCODING");
	}
}

Str str::parse(size_t n) {
	WCHAR buf[30]{};
	_ui64tow_s(n, buf, ARRAYSIZE(buf), 10);
	return Str{buf};
}

Str str::parse(UINT n) {
	WCHAR buf[20]{};
	_ultow_s(n, buf, ARRAYSIZE(buf), 10);
	return Str{buf};
}

Str str::parse(int n) {
	WCHAR buf[20]{};
	_itow_s(n, buf, ARRAYSIZE(buf), 10);
	return Str{buf};
}

Str str::to_wide(const char *s) {
	Res<Str> res = parse({ reinterpret_cast<BYTE*>(const_cast<char*>(s)), static_cast<size_t>(lstrlenA(s)) });
	if (!res) [[unlikely]] {
	#ifdef _DEBUG
		MessageBoxW(nullptr, L"String conversion fail", res.err_ref().ptr(), MB_ICONERROR);
	#endif
		return Str{}; // should never happen
	}
	return res.ok_move();
}

Str operator+(StrVw a, StrVw b) {
	Str s{};
	s.buf_reserve(a.len() + b.len() + 1).append(a).append(b);
	return s;
}
