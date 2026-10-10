#pragma once
#include <process.h>
#include "str.hpp"

namespace lib {

	/// Calls CreateProcess() with cmdLine.
	Res<DWORD> run_cmd_sync(StrVw cmdLine);

	/// Measures a time interval.
	class StopWatch final {
	public:
		StopWatch();
		StopWatch& restart();
		size_t ellapsed_ms() const;
		Str ellapsed_fmt() const;
	private:
		LARGE_INTEGER _freq, _t0;
	};

	/// Manages a size_t to perform atomic operations.
	class AtomicSizet final {
	public:
		explicit constexpr AtomicSizet(size_t initial = 0) : _val{static_cast<decltype(_val)>(initial)} { }

		AtomicSizet(const AtomicSizet&) = delete;
		AtomicSizet& operator=(const AtomicSizet&) = delete; // non-copyable

		size_t operator++();
		size_t operator++(int);
		size_t operator--();
		size_t operator--(int);
		size_t read() const;
		void write(size_t val);
	private:
	#ifdef _WIN64
		volatile LONG64 _val;
	#else
		volatile LONG _val;
	#endif
	};

	/// Synchronizes shared data among multiple threads.
	class Mutex final {
	public:
		/// Manages the lifetime of a Mutex lock.
		class Lock final {
		public:
			Lock(const Lock&) = delete;
			Lock& operator=(const Lock&) = delete; // non-copyable
			Lock(Lock&&) = delete;
			Lock& operator=(Lock&&) = delete; // non-movable

			~Lock() { _mutex.unlock(); }
			explicit Lock(Mutex &mutex) : _mutex{mutex} { _mutex.lock(); }
		private:
			Mutex &_mutex;
		};

		Mutex(const Mutex&) = delete;
		Mutex& operator=(const Mutex&) = delete; // non-copyable
		Mutex(Mutex&&) = delete;
		Mutex& operator=(Mutex&&) = delete; // non-movable

		~Mutex()        { DeleteCriticalSection(&_cs); }
		Mutex() : _cs{} { InitializeCriticalSection(&_cs); }
		void lock()     { EnterCriticalSection(&_cs); }
		void unlock()   { LeaveCriticalSection(&_cs); }
	private:
		CRITICAL_SECTION _cs;
	};

	/// Spawns a new, detached thread with _beginthreadex(), and runs the lambda.
	/// `[]() -> void { }`
	template<typename F>
	void run_new_thread(F &&fun) {
		struct Context final {
			F fun;
			static unsigned __stdcall entry_point(void *param) {
				Context *pCtx = reinterpret_cast<Context*>(param);
				pCtx->fun();
				pCtx->~Context();
				free(pCtx);
				return 0;
			}
		};
		void *pRaw = malloc(sizeof(Context));
		if (!pRaw) [[unlikely]] {
			MessageBoxW(nullptr, L"Failed to allocate thread memory.", L"Thread allocation fail", MB_ICONERROR);
			return;
		}
	#ifdef _DEBUG
		OutputDebugStringW(L">> Thread alloc made!\n");
	#endif
		Context *pCtx = new (pRaw) Context{move(fun)};
		uintptr_t hThread = _beginthreadex(nullptr, 0, &Context::entry_point, pCtx, 0, nullptr);
		if (!hThread) [[unlikely]] {
			pCtx->~Context();
			free(pCtx);
		} else [[likely]] {
			CloseHandle(reinterpret_cast<HANDLE>(hThread));
		}
	}

	/// Stores a lambda with type-erasure.
	/// `[]() -> void { }`
	class Lambda final {
	public:
		~Lambda();
		constexpr Lambda() : _pFun{nullptr}, _call{nullptr}, _destroy{nullptr} { }

		template<typename F>
		Lambda(F &&fun) : Lambda{} {
			void *pFunRaw = malloc(sizeof(F));
			if (!pFunRaw) [[unlikely]] {
				MessageBoxW(nullptr, L"Failed to allocate lambda memory.", L"Lambda allocation fail", MB_ICONERROR);
				return;
			}
		#ifdef _DEBUG
			OutputDebugStringW(L">> Lambda alloc made!\n");
		#endif
			_pFun = new (pFunRaw) F{reinterpret_cast<F&&>(fun)};
			_call = [](void *p) {
				(*reinterpret_cast<F*>(p))();
			};
			_destroy = [](void *p) {
				reinterpret_cast<F*>(p)->~F();
			};
		}

		constexpr Lambda(Lambda &&other) : _pFun{other._pFun}, _call{other._call}, _destroy{other._destroy} {
			other._pFun = other._call = other._destroy = nullptr;
		}

		Lambda& operator=(Lambda &&other);
		void call();
	private:
		void *_pFun;
		void (*_call)(void*);
		void (*_destroy)(void*);
	};

	/// Automates OleInitialize and OleUninitialize calls.
	class OleInit final {
	public:
		~OleInit();
		OleInit();
	};

}

/// FILETIME utilities.
namespace lib::time {

	FILETIME& add_msec(FILETIME &ft, size_t numMsecs);
	inline FILETIME& add_sec(FILETIME &ft, size_t numSecs)   { return add_msec(ft, numSecs * 1000); }
	inline FILETIME& add_min(FILETIME &ft, size_t numMins)   { return add_sec(ft, numMins * 60); }
	inline FILETIME& add_hour(FILETIME &ft, size_t numHours) { return add_sec(ft, numHours * 60); }
	inline FILETIME& add_day(FILETIME &ft, size_t numDays)   { return add_hour(ft, numDays * 24); }
	SYSTEMTIME& add_msec(SYSTEMTIME &st, size_t numMsecs);
	inline SYSTEMTIME& add_sec(SYSTEMTIME &st, size_t numSecs)   { return add_msec(st, numSecs * 1000); }
	inline SYSTEMTIME& add_min(SYSTEMTIME &st, size_t numMins)   { return add_sec(st, numMins * 60); }
	inline SYSTEMTIME& add_hour(SYSTEMTIME &st, size_t numHours) { return add_min(st, numHours * 60); }
	inline SYSTEMTIME& add_day(SYSTEMTIME &st, size_t numDays)   { return add_hour(st, numDays * 24); }
	[[nodiscard]] size_t diff_ms(const FILETIME &a, const FILETIME &b);
	[[nodiscard]] size_t diff_ms(const SYSTEMTIME &a, const SYSTEMTIME &b);
	[[nodiscard]] FILETIME now();
	[[nodiscard]] FILETIME to_filetime(const SYSTEMTIME &st);
	[[nodiscard]] SYSTEMTIME to_systemtime(const FILETIME &ft);

}

[[nodiscard]] inline bool operator==(const FILETIME &a, const FILETIME &b) { return a.dwLowDateTime == b.dwLowDateTime && a.dwHighDateTime == b.dwHighDateTime; }
[[nodiscard]] inline bool operator<(const FILETIME &a, const FILETIME &b)  { return CompareFileTime(&a, &b) < 0; }
[[nodiscard]] inline bool operator>(const FILETIME &a, const FILETIME &b)  { return CompareFileTime(&a, &b) > 0; }
