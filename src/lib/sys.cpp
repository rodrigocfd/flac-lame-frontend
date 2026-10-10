#include "sys.hpp"
#include "ole2.h"
using namespace lib;

Res<DWORD> lib::run_cmd_sync(StrVw cmdLine) {
	SECURITY_ATTRIBUTES sa{
		.nLength = sizeof(SECURITY_ATTRIBUTES),
		.bInheritHandle = TRUE,
	};
	STARTUPINFOW si{
		.cb = sizeof(STARTUPINFOW),
		.dwFlags = STARTF_USESHOWWINDOW,
		.wShowWindow = SW_SHOW,
	};
	PROCESS_INFORMATION pi{};
	DWORD exitCode = 1; // returned by executed program
	Str cmdLine2 = cmdLine; // https://devblogs.microsoft.com/oldnewthing/20090601-00/?p=18083

	if (!CreateProcessW(nullptr, cmdLine2.ptr(), &sa, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) [[unlikely]] {
		return make_err<DWORD>(str::fmt_err(GetLastError(), true));
	}

	WaitForSingleObject(pi.hProcess, INFINITE); // block the thread until the process finishes
	GetExitCodeProcess(pi.hProcess, &exitCode);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return make_ok<DWORD>(exitCode);
}


StopWatch::StopWatch()
	: _freq{}, _t0{}
{
	QueryPerformanceFrequency(&_freq);
	restart();
}

StopWatch& StopWatch::restart() {
	QueryPerformanceCounter(&_t0);
	return *this;
}

size_t StopWatch::ellapsed_ms() const {
	LARGE_INTEGER tNow{};
	QueryPerformanceCounter(&tNow);

	const ULONGLONG ticks = static_cast<ULONGLONG>(tNow.QuadPart - _t0.QuadPart);
	return static_cast<size_t>((ticks * 1000 + _freq.QuadPart / 2) / _freq.QuadPart); // round ms
}

Str StopWatch::ellapsed_fmt() const {
	const size_t totalMs = ellapsed_ms();
	const size_t SEC  = 1000;
	const size_t MIN  = 60 * SEC;
	const size_t HOUR = 60 * MIN;

	const size_t hour = (totalMs - (totalMs % HOUR)) / HOUR;
	size_t min = totalMs - hour * HOUR;
	min = (min - (min % MIN)) / MIN;
	size_t sec = totalMs - hour * HOUR - min * MIN;
	sec = (sec - (sec % SEC)) / SEC;
	const size_t ms = totalMs - hour * HOUR - min * MIN - sec * SEC;

	if      (hour > 0) return str::fmt(L"%u:%02u:%02u.%03u", hour, min, sec, ms);
	if      (min > 0)  return str::fmt(L"%u:%02u.%03u", min, sec, ms);
	else if (sec > 0)  return str::fmt(L"%g s", static_cast<float>(totalMs) / SEC);
	else               return str::fmt(L"%u ms", totalMs);
}


size_t AtomicSizet::operator++() {
#ifdef _WIN64
	return static_cast<size_t>(InterlockedIncrement64(&_val));
#else
	return static_cast<size_t>(InterlockedIncrement(&_val));
#endif
}

size_t AtomicSizet::operator++(int) {
#ifdef _WIN64
	return static_cast<size_t>(InterlockedIncrement64(&_val) - 1);
#else
	return static_cast<size_t>(InterlockedIncrement(&_val) - 1);
#endif
}

size_t AtomicSizet::operator--() {
#ifdef _WIN64
	return static_cast<size_t>(InterlockedDecrement64(&_val));
#else
	return static_cast<size_t>(InterlockedDecrement(&_val));
#endif
}

size_t AtomicSizet::operator--(int) {
#ifdef _WIN64
	return static_cast<size_t>(InterlockedDecrement64(&_val) + 1);
#else
	return static_cast<size_t>(InterlockedDecrement(&_val) + 1);
#endif
}

size_t AtomicSizet::read() const {
#ifdef _WIN64
	return static_cast<size_t>(
		InterlockedCompareExchange64(const_cast<volatile LONG64*>(&_val), 0, 0));
#else
	return static_cast<size_t>(
		InterlockedCompareExchange(const_cast<volatile LONG*>(&_val), 0, 0));
#endif
}

void AtomicSizet::write(size_t val) {
#ifdef _WIN64
	InterlockedExchange64(&_val, static_cast<LONG64>(val));
#else
	InterlockedExchange(&_val, static_cast<LONG>(val));
#endif
}


Lambda::~Lambda() {
	if (_pFun) {
		_destroy(_pFun);
		free(_pFun);
	}
	_pFun = _call = _destroy = nullptr;
}

Lambda& Lambda::operator=(Lambda &&other) {
	this->~Lambda();
	swap(_pFun, other._pFun);
	swap(_call, other._call);
	swap(_destroy, other._destroy);
	return *this;
}

void Lambda::call() {
	if (_pFun)
		_call(_pFun);
}


OleInit::~OleInit() {
	OleUninitialize();
}

OleInit::OleInit() {
	OleInitialize(nullptr);
}


FILETIME& time::add_msec(FILETIME &ft, size_t numMsecs) {
	reinterpret_cast<ULARGE_INTEGER*>(&ft)->QuadPart += numMsecs * 10'000;
	return ft;
}

SYSTEMTIME& time::add_msec(SYSTEMTIME &st, size_t numMsecs) {
	FILETIME ft = to_filetime(st);
	add_msec(ft, numMsecs);
	st = to_systemtime(ft);
	return st;
}

size_t time::diff_ms(const FILETIME &a, const FILETIME &b) {
	ULONGLONG uA = reinterpret_cast<const ULARGE_INTEGER*>(&a)->QuadPart;
	ULONGLONG uB = reinterpret_cast<const ULARGE_INTEGER*>(&b)->QuadPart;
	return static_cast<size_t>( (uA > uB ? (uA - uB) : (uB - uA)) / 10'000 );
}

size_t time::diff_ms(const SYSTEMTIME &a, const SYSTEMTIME &b) {
	return diff_ms(to_filetime(a), to_filetime(b));
}

FILETIME time::now() {
	FILETIME ftUtc{}, ftLocal{};
	GetSystemTimePreciseAsFileTime(&ftUtc);
	FileTimeToLocalFileTime(&ftUtc, &ftLocal);
	return ftLocal;
}

FILETIME time::to_filetime(const SYSTEMTIME &st) {
	FILETIME ft{};
	SystemTimeToFileTime(&st, &ft);
	return ft;
}

SYSTEMTIME time::to_systemtime(const FILETIME &ft) {
	SYSTEMTIME st{};
	FileTimeToSystemTime(&ft, &st);
	return st;
}
