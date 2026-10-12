#pragma once
#include "str.hpp"
#include <combaseapi.h>

namespace lib {

	/// A class derived from IUnknown, representing a COM object.
	template<typename T>
	concept IUnkDerived = is_base<IUnknown, T>;

	/// Templated COM smart pointer.
	template<IUnkDerived T>
	class ComPtr final {
	public:
		~ComPtr() { release(); }
		constexpr explicit ComPtr(T *ptr = nullptr) : _ptr{ptr} { }
		constexpr ComPtr(ComPtr &&other)            : _ptr{other._ptr} { other._ptr = nullptr; }
		ComPtr(const ComPtr &other)                 : ComPtr{} { operator=(other); }

		ComPtr& operator=(T *p);
		ComPtr& operator=(const ComPtr &other);
		ComPtr& operator=(ComPtr &&other);

		[[nodiscard]] constexpr const T* operator->() const { return _ptr; }
		[[nodiscard]] constexpr T* operator->()             { return _ptr; }
		[[nodiscard]] constexpr const T* ptr() const        { return _ptr; }
		[[nodiscard]] constexpr T* ptr()                    { return _ptr; }
		Res<void> co_create_instance(REFCLSID clsid, DWORD clsctx = CLSCTX_INPROC_SERVER);
		[[nodiscard]] T* leak();
		void release();

		template<typename Q = T>
		[[nodiscard]] constexpr Q** pptr() { return reinterpret_cast<Q**>(&_ptr); }

		template<IUnkDerived Q>
		[[nodiscard]] Res<ComPtr<Q>> query_interface() const;

	private:
		T *_ptr = nullptr;
	};

}

template<lib::IUnkDerived T>
lib::ComPtr<T>& lib::ComPtr<T>::operator=(const ComPtr &other) {
	release();
	if (other._ptr) {
		other._ptr->AddRef(); // we're effectively cloning the COM pointer
		_ptr = other._ptr;
	}
	return *this;
}

template<lib::IUnkDerived T>
lib::ComPtr<T>& lib::ComPtr<T>::operator=(ComPtr &&other) {
	release();
	swap(_ptr, other._ptr);
	return *this;
}

template<lib::IUnkDerived T>
lib::ComPtr<T>& lib::ComPtr<T>::operator=(T *ptr) {
	release();
	_ptr = ptr; // take ownership
	return *this;
}

template<lib::IUnkDerived T>
lib::Res<void> lib::ComPtr<T>::co_create_instance(REFCLSID clsid, DWORD clsctx) {
	release();
	if (HRESULT hr = CoCreateInstance(clsid, nullptr, clsctx, IID_PPV_ARGS(&_ptr)); FAILED(hr)) [[unlikely]] {
		return make_err<void>(str::fmt_err(hr, true));
	}
	return make_ok<void>();
}

template<lib::IUnkDerived T>
T* lib::ComPtr<T>::leak() {
	T *pOld = _ptr;
	_ptr = nullptr;
	return pOld;
}

template<lib::IUnkDerived T>
void lib::ComPtr<T>::release() {
	if (_ptr) {
		_ptr->Release();
		_ptr = nullptr;
	}
}

template<lib::IUnkDerived T>
template<lib::IUnkDerived Q>
lib::Res<lib::ComPtr<Q>> lib::ComPtr<T>::query_interface() const {
	Q *pQueried = nullptr;
	if (HRESULT hr = _ptr->QueryInterface(IID_PPV_ARGS(&pQueried)); FAILED(hr)) [[unlikely]] {
		return make_err<ComPtr<Q>>(str::fmt_err(hr, true));
	}
	return make_ok<ComPtr<Q>>(ComPtr<Q>{pQueried});
}
