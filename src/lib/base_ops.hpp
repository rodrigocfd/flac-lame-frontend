#pragma once
#include <vcruntime_new.h>

#include <sdkddkver.h>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace _lib_internal {
	template<typename T> struct RemoveRef       { using type = T; };
	template<typename T> struct RemoveRef<T&>   { using type = T; };
	template<typename T> struct RemoveRef<T&&>  { using type = T; };
	template<typename T> struct IsLvalueRef     { static constexpr bool value = false; };
	template<typename T> struct IsLvalueRef<T&> { static constexpr bool value = true; };
	template<typename T> struct IsPtr           { static constexpr bool value = false; };
	template<typename T> struct IsPtr<T*>       { static constexpr bool value = true; };

	template<typename Base, typename Derived>
	struct IsBase {
	private:
		static constexpr char test(const Base*);
		static constexpr int  test(...);
	public:
		static constexpr bool value = sizeof(test(static_cast<Derived*>(nullptr))) == sizeof(char);
	};
}

namespace lib {
	/// Forms lvalue reference to const type of t.
	template<typename T>
	[[nodiscard]] constexpr const T& as_const(T &t) { return t; }

	/// Forms lvalue reference to const type of t.
	template<typename T>
	void as_const(const T&&) = delete;

	/// Forwards lvalues as either lvalues or as rvalues, depending on T.
	template<typename T>
	[[nodiscard]] constexpr T&& fwd(typename _lib_internal::RemoveRef<T>::type &t) {
		return static_cast<T&&>(t);
	}

	/// Forwards lvalues as either lvalues or as rvalues, depending on T.
	template<typename T>
	[[nodiscard]] constexpr T&& fwd(typename _lib_internal::RemoveRef<T>::type &&t) {
		static_assert(!_lib_internal::IsLvalueRef<T>::value, "Cannot forward rvalue as lvalue.");
		return static_cast<T&&>(t);
	}

	/// Returns true if Base is a base class of Derived.
	template<typename Base, typename Derived>
	inline constexpr bool is_base = _lib_internal::IsBase<Base, Derived>::value;

	/// Returns true if T is a pointer to object or function.
	template<typename T>
	inline constexpr bool is_ptr = _lib_internal::IsPtr<T>::value;

	/// Returns the greater of the given values.
	template<typename T>
	[[nodiscard]] constexpr T max(T a, T b) { return (a > b) ? a : b; }

	/// Returns the smaller of the given values.
	template<typename T>
	[[nodiscard]] constexpr T min(T a, T b) { return (a < b) ? a : b; }

	/// Applies move semantics to the given value.
	template<typename T>
	[[nodiscard]] typename _lib_internal::RemoveRef<T>::type&& move(T &&value) {
		return static_cast<typename _lib_internal::RemoveRef<T>::type&&>(value);
	}

	/// Exchanges the given values.
	template<typename T>
	void swap(T &a, T &b) {
		T temp = move(a);
		a = move(b);
		b = move(temp);
	}

	/// Maximum value of size_t, representing a not found or absent state.
	inline constexpr size_t NPOS = static_cast<size_t>(-1);
}

namespace lib {

	template<typename A, typename B> class Var2;
	template<typename A, typename B, typename C> class Var3;

	/// Variant utilities.
	namespace var {
		template<typename A, typename B, typename ...Args> Var2<A, B> make_2a(Args &&...args);
		template<typename A, typename B, typename ...Args> Var2<A, B> make_2b(Args &&...args);
		template<typename A, typename B, typename C, typename ...Args> Var3<A, B, C> make_3a(Args &&...args);
		template<typename A, typename B, typename C, typename ...Args> Var3<A, B, C> make_3b(Args &&...args);
		template<typename A, typename B, typename C, typename ...Args> Var3<A, B, C> make_3c(Args &&...args);
	}

	/// A variant type for 2 values.
	template<typename A, typename B>
	class Var2 final {
	public:
		~Var2() {
			switch (_cur) {
				case 0: _a.~A(); break;
				case 1: _b.~B();
			}
			_cur = NPOS;
		}

		Var2(Var2 &&other)      : Var2{} { operator=(move(other)); }
		Var2(const Var2 &other) : Var2{} { operator=(other); }

		Var2& operator=(Var2 &&other) {
			this->~Var2();
			switch (other._cur) {
				case 0: new (&_a) A{move(other._a)}; break;
				case 1: new (&_b) B{move(other._b)};
			}
			_cur = other._cur; // note that other keeps the same _cur, but moved
			return *this;
		}

		Var2& operator=(const Var2 &other) {
			this->~Var2();
			switch (other._cur) {
				case 0: new (&_a) A{other._a}; break;
				case 1: new (&_b) B{other._b};
			}
			_cur = other._cur;
			return *this;
		}

		[[nodiscard]] constexpr size_t cur() const     { return _cur; }
		[[nodiscard]] constexpr const A& a_ref() const { _check(0, L"Bad Var2 A retrieval."); return _a; }
		[[nodiscard]] constexpr A& a_ref()             { _check(0, L"Bad Var2 A retrieval."); return _a; }
		[[nodiscard]] constexpr const B& b_ref() const { _check(1, L"Bad Var2 B retrieval."); return _b; }
		[[nodiscard]] constexpr B& b_ref()             { _check(1, L"Bad Var2 B retrieval."); return _b; }
		[[nodiscard]] A a_move()                       { return move(a_ref()); }
		[[nodiscard]] B b_move()                       { return move(b_ref()); }

	private:
		constexpr Var2() : _cur{NPOS} { }

		constexpr void _check([[maybe_unused]] size_t theCur, [[maybe_unused]] const WCHAR *text) const {
		#ifdef _DEBUG
			if (_cur != theCur && !__builtin_is_constant_evaluated()) [[unlikely]] {
				MessageBoxW(nullptr, text, L"Crash!", MB_ICONERROR);
			}
		#endif
		}

		template<typename A, typename B, typename ...Args>
		friend Var2<A, B> var::make_2a(Args &&...args);
		template<typename A, typename B, typename ...Args>
		friend Var2<A, B> var::make_2b(Args &&...args);

		size_t _cur;
		union { A _a; B _b; };
	};

	/// A variant type for 3 values.
	template<typename A, typename B, typename C>
	class Var3 final {
	public:
		~Var3() {
			switch (_cur) {
				case 0: _a.~A(); break;
				case 1: _b.~B(); break;
				case 2: _c.~C();
			}
			_cur = NPOS;
		}

		Var3(Var3 &&other)      : Var3{} { operator=(move(other)); }
		Var3(const Var3 &other) : Var3{} { operator=(other); }

		Var3& operator=(Var3 &&other) {
			this->~Var3();
			switch (other._cur) {
				case 0: new (&_a) A{move(other._a)}; break;
				case 1: new (&_b) B{move(other._b)}; break;
				case 2: new (&_c) C{move(other._c)};
			}
			_cur = other._cur; // note that other keeps the same _cur, but moved
			return *this;
		}

		Var3& operator=(const Var3 &other) {
			this->~Var3();
			switch (other._cur) {
				case 0: new (&_a) A{other._a}; break;
				case 1: new (&_b) B{other._b}; break;
				case 2: new (&_c) C{other._c};
			}
			_cur = other._cur;
			return *this;
		}

		[[nodiscard]] constexpr size_t cur() const     { return _cur; }
		[[nodiscard]] constexpr const A& a_ref() const { _check(0, L"Bad Var3 A retrieval."); return _a; }
		[[nodiscard]] constexpr A& a_ref()             { _check(0, L"Bad Var3 A retrieval."); return _a; }
		[[nodiscard]] constexpr const B& b_ref() const { _check(1, L"Bad Var3 B retrieval."); return _b; }
		[[nodiscard]] constexpr B& b_ref()             { _check(1, L"Bad Var3 B retrieval."); return _b; }
		[[nodiscard]] constexpr const C& c_ref() const { _check(2, L"Bad Var3 C retrieval."); return _c; }
		[[nodiscard]] constexpr C& c_ref()             { _check(2, L"Bad Var3 C retrieval."); return _c; }
		[[nodiscard]] A a_move()                       { return move(a_ref()); }
		[[nodiscard]] B b_move()                       { return move(b_ref()); }
		[[nodiscard]] C c_move()                       { return move(c_ref()); }

	private:
		constexpr Var3() : _cur{NPOS} { }

		constexpr void _check(size_t theCur, const WCHAR *text) const {
		#ifdef _DEBUG
			if (_cur != theCur && !__builtin_is_constant_evaluated()) [[unlikely]] {
				MessageBoxW(nullptr, text, L"Crash!", MB_ICONERROR);
			}
		#endif
		}

		template<typename A, typename B, typename C, typename ...Args>
		friend Var3<A, B, C> var::make_3a(Args &&...args);
		template<typename A, typename B, typename C, typename ...Args>
		friend Var3<A, B, C> var::make_3b(Args &&...args);
		template<typename A, typename B, typename C, typename ...Args>
		friend Var3<A, B, C> var::make_3c(Args &&...args);

		size_t _cur;
		union { A _a; B _b; C _c; };
	};

	namespace var {
		/// Constructs a variant for 2 values, containing 1st type.
		template<typename A, typename B, typename ...Args>
		[[nodiscard]] lib::Var2<A, B> make_2a(Args &&...args) {
			lib::Var2<A, B> var{};
			new (&var._a) A(fwd<Args>(args)...);
			var._cur = 0;
			return var;
		}
		/// Constructs a variant for 2 values, containing 2nd type.
		template<typename A, typename B, typename ...Args>
		[[nodiscard]] lib::Var2<A, B> make_2b(Args &&...args) {
			lib::Var2<A, B> var{};
			new (&var._b) B(fwd<Args>(args)...);
			var._cur = 1;
			return var;
		}

		/// Constructs a variant for 3 values, containing 1st type.
		template<typename A, typename B, typename C, typename ...Args>
		[[nodiscard]] lib::Var3<A, B, C> make_3a(Args &&...args) {
			lib::Var3<A, B, C> var{};
			new (&var._a) A(fwd<Args>(args)...);
			var._cur = 0;
			return var;
		}
		/// Constructs a variant for 3 values, containing 2nd type.
		template<typename A, typename B, typename C, typename ...Args>
		[[nodiscard]] lib::Var3<A, B, C> make_3b(Args &&...args) {
			lib::Var3<A, B, C> var{};
			new (&var._b) B(fwd<Args>(args)...);
			var._cur = 1;
			return var;
		}
		/// Constructs a variant for 3 values, containing 3rd type.
		template<typename A, typename B, typename C, typename ...Args>
		[[nodiscard]] lib::Var3<A, B, C> make_3c(Args &&...args) {
			lib::Var3<A, B, C> var{};
			new (&var._c) C(fwd<Args>(args)...);
			var._cur = 2;
			return var;
		}
	}

}

namespace lib {

	/// Stores 2 heterogeneous as a single unit.
	template<typename A, typename B>
	struct Pair final {
		A a;
		B b;
	};

	/// Stores 3 heterogeneous as a single unit.
	template<typename A, typename B, typename C>
	struct Triple final {
		A a;
		B b;
		C c;
	};

	/// Manages a value which may or may not be present.
	template<typename T>
	class Opt final {
	public:
		[[nodiscard]] constexpr bool has_val() const     { return _obj.cur() == 0; }
		[[nodiscard]] constexpr operator bool() const    { return has_val(); }
		[[nodiscard]] constexpr const T& val_ref() const { return _obj.a_ref(); }
		[[nodiscard]] constexpr T& val_ref()             { return _obj.a_ref(); }
		[[nodiscard]] T val_move()                       { return _obj.a_move(); }

		/// Lambda signature:
		/// `[](const T&) -> U { }`
		template<typename U, typename F>
		[[nodiscard]] Opt<U> map_ref(F &&fun) const {
			return has_val() ? make_opt<U>( move(fun(val_ref())) ) : make_none<U>();
		}
		/// Lambda signature:
		/// `[](T&&) -> U { }`
		template<typename U, typename F>
		[[nodiscard]] Opt<U> map_move(F &&fun) {
			return has_val() ? make_opt<U>( move(fun(val_move())) ) : make_none<U>();
		}

	private:
		Opt(Var2<T, BYTE> &&obj) : _obj{move(obj)} { }

		template<typename T, typename ...Args> friend Opt<T> make_opt(Args &&...args);
		template<typename T> friend Opt<T> make_none();

		Var2<T, BYTE> _obj;
	};

	/// Constructs an Opt with an actual value.
	template<typename T, typename ...Args>
	[[nodiscard]] Opt<T> make_opt(Args &&...args) {
		return Opt{var::make_2a<T, BYTE>(fwd<Args>(args)...)};
	}
	/// Constructs an empty Opt.
	template<typename T>
	[[nodiscard]] Opt<T> make_none() {
		return Opt{var::make_2b<T, BYTE>(static_cast<BYTE>(0))}; // dummy
	}

	/// Manages a heap-allocated object.
	template<typename T>
	class Ptr final {
	public:
		~Ptr() { this->free(); };
		constexpr Ptr()                : _ptr{nullptr} { }
		constexpr explicit Ptr(T *ptr) : _ptr{ptr} { }
		constexpr Ptr(Ptr &&other)     : _ptr{other._ptr} { other._ptr = nullptr; }

		template<typename U> requires is_base<T, U>
		constexpr Ptr(Ptr<U> &&other) : _ptr{other.leak()} { }

		[[nodiscard]] constexpr const T* operator->() const { return _ptr; }
		[[nodiscard]] constexpr T* operator->()             { return _ptr; }
		[[nodiscard]] constexpr const T* ptr() const        { return _ptr; } // Returns the stored pointer.
		[[nodiscard]] constexpr T* ptr()                    { return _ptr; } // Returns the stored pointer.

		Ptr& operator=(T *ptr) {
			this->free();
			_ptr = ptr;
			return *this;
		}
		Ptr& operator=(Ptr &&other) {
			this->free();
			swap(_ptr, other._ptr);
			return *this;
		}
		void free() {
			if (_ptr) {
				_ptr->~T();
				::free(_ptr);
				_ptr = nullptr;
			}
		}
		[[nodiscard]] constexpr T* leak() {
			T *ptr = _ptr;
			_ptr = nullptr;
			return ptr;
		}

	private:
		template<typename T, typename ...Args>
		friend Ptr<T> make_ptr(Args &&...args);

		T *_ptr;
	};

	/// Constructs a Ptr, a heap-allocated object.
	template<typename T, typename ...Args>
	[[nodiscard]] Ptr<T> make_ptr(Args &&...args) {
		Ptr<T> obj{};
		T *pNew = reinterpret_cast<T*>(malloc(sizeof(T)));
		if (!pNew) [[unlikely]] {
			MessageBoxW(nullptr, L"Failed to allocate Ptr memory.", L"Allocation fail", MB_ICONERROR);
		} else [[likely]] {
		#ifdef _DEBUG
			OutputDebugStringW(L">> Ptr alloc made!\n");
		#endif
			obj._ptr = pNew;
			new (obj._ptr) T{static_cast<T>(fwd<Args>(args))...};
		}
		return obj;
	}

}
