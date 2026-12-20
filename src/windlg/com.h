#pragma once
#include <expected>

#include <sdkddkver.h>
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <type_traits>
#include <combaseapi.h>

namespace wd {

	/// Templated COM smart pointer.
	template<typename T>
		requires std::is_base_of_v<IUnknown, T>
	class ComPtr final {
	public:
		~ComPtr() { release(); }
		ComPtr() = default;
		constexpr explicit ComPtr(T *p) : _p{p} { }

		ComPtr(const ComPtr &other) { operator=(other); }
		ComPtr& operator=(const ComPtr &other) {
			release();
			if (other._p) {
				other._p->AddRef(); // we're effectively cloning the COM pointer
				_p = other._p;
			}
			return *this;
		}

		constexpr ComPtr(ComPtr &&other) : _p{other._p} { other._p = nullptr; }
		ComPtr& operator=(ComPtr &&other) {
			release();
			std::swap(_p, other._p);
			return *this;
		}

		ComPtr& operator=(T *p) {
			release();
			_p = p; // take ownership
			return *this;
		}

		[[nodiscard]] constexpr T* operator->() const { return _p; }
		[[nodiscard]] constexpr T* ptr() const        { return _p; }

		template<typename Q = T>
		[[nodiscard]] constexpr Q** pptr() { return reinterpret_cast<Q**>(&_p); }

		[[nodiscard]] T* leak() {
			T *ptr = _p;
			_p = nullptr;
			return ptr;
		}

		std::expected<void, HRESULT> co_create_instance(REFCLSID clsid, DWORD clsctx = CLSCTX_INPROC_SERVER) {
			release();
			if (HRESULT hr = CoCreateInstance(clsid, nullptr, clsctx, IID_PPV_ARGS(&_p)); FAILED(hr)) [[unlikely]] {
				return std::unexpected{hr};
			}
			return {};
		}

		template<typename Q>
			requires std::is_base_of_v<IUnknown, Q>
		[[nodiscard]] std::expected<ComPtr<Q>, HRESULT> query_interface() const {
			Q *pQueried = nullptr;
			if (HRESULT hr = _p->QueryInterface(IID_PPV_ARGS(&pQueried)); FAILED(hr)) [[unlikely]] {
				return std::unexpected{hr};
			}
			return ComPtr<Q>{pQueried};
		}

		void release() {
			if (_p) {
				_p->Release();
				_p = nullptr;
			}
		}

	private:
		T *_p = nullptr;
	};

}
