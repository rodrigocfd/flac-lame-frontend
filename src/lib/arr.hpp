#pragma once
#include <stdlib.h>
#include "base_ops.hpp"

namespace lib {

	template<typename T>
	class VecVw;

	/// Manages a fixed-size array.
	template<typename T, size_t N>
	class Arr final {
	public:
		/// Number of elements of this fixed-size array.
		static inline constexpr size_t SZ = N;

		constexpr Arr() : _arr{} { }
		constexpr Arr(const Arr &other) { operator=(other); }

		template<typename ...Args> requires (sizeof...(Args) == N)
		constexpr Arr(Args &&...elems)
			: _arr{static_cast<T>(fwd<Args>(elems))...} { }

		constexpr Arr& operator=(const Arr &other);

		[[nodiscard]] constexpr const T& operator[](size_t index) const { return _arr[index]; }
		[[nodiscard]] constexpr T& operator[](size_t index)             { return _arr[index]; }
		[[nodiscard]] constexpr const T& last() const                   { return _arr[N - 1]; }
		[[nodiscard]] constexpr T& last()                               { return _arr[N - 1]; }
		[[nodiscard]] constexpr const T* ptr() const                    { return _arr; }
		[[nodiscard]] constexpr T* ptr()                                { return _arr; }
		[[nodiscard]] constexpr bool operator==(const Arr &other) const;
		[[nodiscard]] constexpr const T* begin() const                  { return ptr(); }
		[[nodiscard]] constexpr T* begin()                              { return ptr(); }
		[[nodiscard]] constexpr const T* end() const                    { return ptr() + SZ; }
		[[nodiscard]] constexpr T* end()                                { return ptr() + SZ; }
		[[nodiscard]] constexpr size_t find(const T &elem) const;

		/// Lambda signature:
		/// `[](const T&) -> bool { }`
		template<typename F>
		[[nodiscard]] size_t find_if(F &&predFun) const;

		Arr& set_all(T &&val);
		Arr& set_all(const T& val);

	private:
		T _arr[N];
	};

	template<typename T, typename... U>
	Arr(T, U...) -> Arr<T, 1 + sizeof...(U)>; // ctor deduction guide

	/// Manages a sequential heap-allocated buffer.
	template<typename T>
	class Vec final {
	public:
		~Vec();
		constexpr Vec()       : _ptr{nullptr}, _cap{0}, _sz{0} { }
		Vec(VecVw<T> view)    : Vec{} { operator=(view); }
		constexpr Vec(Vec &&other);
		Vec(const Vec &other) : Vec{} { operator=(other); }

		template<size_t N>
		constexpr Vec(T (&&elems)[N]) : Vec{} { append_vec(elems); }

		Vec& operator=(VecVw<T> view);
		Vec& operator=(Vec &&other);
		Vec& operator=(const Vec &other);

		[[nodiscard]] constexpr const T& operator[](size_t index) const { return _ptr[index]; }
		[[nodiscard]] constexpr T& operator[](size_t index)             { return _ptr[index]; }
		[[nodiscard]] constexpr const T& last() const                   { return _ptr[_sz - 1]; }
		[[nodiscard]] constexpr T& last()                               { return _ptr[_sz - 1]; }
		[[nodiscard]] constexpr const T* ptr() const                    { return _sz ? _ptr : nullptr; }
		[[nodiscard]] constexpr T* ptr()                                { return _sz ? _ptr : nullptr; }
		[[nodiscard]] constexpr size_t cap() const                      { return _cap; }
		[[nodiscard]] constexpr size_t size() const                     { return _sz; }
		[[nodiscard]] constexpr bool is_empty() const                   { return !_sz; }
		[[nodiscard]] constexpr bool operator==(const Vec &other) const;
		[[nodiscard]] constexpr const T* begin() const                  { return ptr(); }
		[[nodiscard]] constexpr T* begin()                              { return ptr(); }
		[[nodiscard]] constexpr const T* end() const                    { return ptr() + size(); }
		[[nodiscard]] constexpr T* end()                                { return ptr() + size(); }

		template<typename ...Args> Vec& append(Args &&...rest);
		Vec& append(T &&elem)      { return insert(size(), move(elem)); }
		Vec& append(const T &elem) { return insert(size(), elem); }
		Vec& append_vec(VecVw<T> other);
		constexpr Vec& backwards();
		Vec& clear();
		T extract(size_t index);
		[[nodiscard]] constexpr size_t find(const T &elem) const;
		Vec& insert(size_t index, T &&element);
		Vec& insert(size_t index, const T &element);
		Vec& reserve(size_t n);
		Vec& resize(size_t n, T &&placeholder);
		Vec& resize(size_t n, const T &placeholder);

		/// Lambda signature:
		/// `[](const T&) -> bool { }`
		template<typename F>
		size_t delete_if(F &&predFun);

		/// Lambda signature:
		/// `[](const T&) -> bool { }`
		template<typename F>
		[[nodiscard]] size_t find_if(F &&predFun) const;

		/// Lambda signature:
		/// `[](const T &a, const T &b) -> bool { }`
		template<typename F>
		Vec& sort(F &&cmpFun);

		/// Calls operator< inside a lambda.
		Vec& sort() { return sort([](const T &a, const T &b) -> bool { return a < b; }); }

	private:
		template<typename F> void _quicksort(size_t first, size_t last, F &&cmpFun);

		T *_ptr;
		size_t _cap;
		size_t _sz;
	};

	/// A non-owning, read-only view over a Vec.
	template<typename T>
	class VecVw final {
	public:
		constexpr VecVw()                              : _ptr{nullptr}, _sz{0} { }
		constexpr VecVw(const T *pData, size_t nElems) : _ptr{pData}, _sz{nElems} { }

		template<size_t N>
		constexpr VecVw(T (&arr)[N]) : _ptr{arr}, _sz{N} { }

		template<size_t N>
		constexpr VecVw(Arr<T, N> &arr) : _ptr{arr.ptr()}, _sz{arr.SZ} { }

		constexpr VecVw(const Vec<T> &vec, size_t offset = 0, size_t nElems = NPOS) :
			_ptr{vec.ptr() + min(offset, vec.size())},
			_sz{nElems == NPOS
				? (vec.size() - min(offset, vec.size()))
				: min(nElems, vec.size() - min(offset, vec.size())) }
			{ }

		constexpr VecVw(const Vec<T> *pVec, size_t offset = 0, size_t nElems = NPOS)
			: VecVw{*pVec, offset, nElems} { }

		[[nodiscard]] constexpr const T& operator[](size_t index) const { return _ptr[index]; }
		[[nodiscard]] constexpr const T& last() const                   { return _ptr[_sz - 1]; }
		[[nodiscard]] constexpr const T* ptr() const                    { return _ptr; }
		[[nodiscard]] constexpr size_t size() const                     { return _sz; }
		[[nodiscard]] constexpr bool is_empty() const                   { return !_sz; }
		[[nodiscard]] constexpr bool operator==(const VecVw &other) const;
		[[nodiscard]] constexpr const T* begin() const                  { return ptr(); }
		[[nodiscard]] constexpr const T* end() const                    { return ptr() + size(); }
		[[nodiscard]] constexpr size_t find(const T &elem) const;
		[[nodiscard]] constexpr VecVw sub(size_t offset = 0, size_t nElems = NPOS) const;

		/// Lambda signature:
		/// `[](const T&) -> bool { }`
		template<typename F>
		[[nodiscard]] size_t find_if(F &&predFun) const;

	private:
		const T *_ptr;
		size_t _sz;
	};

}

template<typename T, size_t N>
constexpr lib::Arr<T, N>& lib::Arr<T, N>::operator=(const Arr &other) {
	for (size_t i = 0; i < N; ++i)
		_arr[i] = other[i];
	return *this;
}

template<typename T, size_t N>
constexpr bool lib::Arr<T, N>::operator==(const Arr &other) const {
	return VecVw{*this} == VecVw{other};
}

template<typename T, size_t N>
constexpr size_t lib::Arr<T, N>::find(const T &elem) const {
	return VecVw{*this}.find(elem);
}

template<typename T, size_t N>
template<typename F>
size_t lib::Arr<T, N>::find_if(F &&predFun) const {
	return VecVw{*this}.find_if(fwd<F>(predFun));
}

template<typename T, size_t N>
lib::Arr<T, N>& lib::Arr<T, N>::set_all(T &&val) {
	for (size_t i = 0; i < N; ++i)
		_arr[i] = move(val);
	return *this;
}

template<typename T, size_t N>
lib::Arr<T, N>& lib::Arr<T, N>::set_all(const T& val) {
	for (size_t i = 0; i < N; ++i)
		_arr[i] = val;
	return *this;
}


template<typename T>
lib::Vec<T>::~Vec() {
	clear();
	if (_ptr)
		free(_ptr);
	_ptr = nullptr;
	_cap = 0;
}

template<typename T>
constexpr lib::Vec<T>::Vec(Vec &&other)
	: _ptr{other._ptr}, _cap{other._cap}, _sz{other._sz}
{
	other._ptr = nullptr;
	other._cap = other._sz = 0;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::operator=(lib::VecVw<T> view) {
	clear();
	reserve(view.size());
	for (size_t i = 0; i < view.size(); ++i)
		new (_ptr + i) T{view[i]};
	_sz = view.size();
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::operator=(Vec &&other) {
	this->~Vec();
	swap(_ptr, other._ptr);
	swap(_cap, other._cap);
	swap(_sz, other._sz);
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::operator=(const Vec &other) {
#ifdef _DEBUG
	OutputDebugStringW(L">> Vec copy!\n");
#endif

	clear();
	reserve(other.size());
	for (size_t i = 0; i < other.size(); ++i)
		new (_ptr + i) T{other[i]};
	_sz = other._sz;
	return *this;
}

template<typename T>
constexpr bool lib::Vec<T>::operator==(const Vec &other) const {
	return VecVw{*this} == VecVw{other};
}

template<typename T>
template<typename ...Args>
lib::Vec<T>& lib::Vec<T>::append(Args &&...args) {
	reserve(size() + sizeof...(args));
	(insert(size(), static_cast<T>(fwd<Args>(args))), ...);
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::append_vec(VecVw<T> other) {
	reserve(size() + other.size());
	for (auto &&elem : other)
		insert(size(), elem);
	return *this;
}

template<typename T>
constexpr lib::Vec<T>& lib::Vec<T>::backwards() {
	for (size_t i = 0, j = size(); i < j / 2; ++i)
		swap(_ptr[i], _ptr[j - 1 - i]);
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::clear() {
	for (size_t i = 0; i < size(); ++i)
		_ptr[i].~T();
	_sz = 0;
	return *this;
}

template<typename T>
T lib::Vec<T>::extract(size_t index) {
	T obj{move(_ptr[index])};
	memmove(_ptr + index, _ptr + index + 1, (size() - index) * sizeof(T));
	--_sz;
	return obj;
}

template<typename T>
constexpr size_t lib::Vec<T>::find(const T &elem) const {
	return VecVw{*this}.find(elem);
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::insert(size_t index, T &&element) {
	index = min(index, size());
	reserve(++_sz);
	memmove(_ptr + index + 1, _ptr + index, (size() - index - 1) * sizeof(T));
	new (_ptr + index) T{move(element)};
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::insert(size_t index, const T &element) {
	index = min(index, size());
	reserve(++_sz);
	memmove(_ptr + index + 1, _ptr + index, (size() - index - 1) * sizeof(T));
	new (_ptr + index) T{element};
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::reserve(size_t n) {
	if (n > _cap) {
		T *pNew = reinterpret_cast<T*>(realloc(_ptr, n * sizeof(T)));
		if (!pNew) [[unlikely]] {
			MessageBoxW(nullptr, L"Failed to allocate Vec memory.", L"Allocation fail", MB_ICONERROR);
		} else [[likely]] {
		#ifdef _DEBUG
			OutputDebugStringW(L">> Vec alloc made!\n");
		#endif
			_ptr = pNew;
			_cap = n;
		}
	}
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::resize(size_t n, T &&placeholder) {
	reserve(n);
	if (n < _sz) {
		for (size_t i = n; i < size(); ++i)
			_ptr[i].~T();
	} else if (n > size()) {
		for (size_t i = size(); i < n; ++i)
			new (_ptr + i) T{move(placeholder)};
	}
	_sz = n;
	return *this;
}

template<typename T>
lib::Vec<T>& lib::Vec<T>::resize(size_t n, const T &placeholder) {
	reserve(n);
	if (n < _sz) {
		for (size_t i = n; i < size(); ++i)
			_ptr[i].~T();
	} else if (n > size()) {
		for (size_t i = size(); i < n; ++i)
			new (_ptr + i) T{placeholder};
	}
	_sz = n;
	return *this;
}

template<typename T>
template<typename F>
size_t lib::Vec<T>::delete_if(F &&predFun) {
	size_t i = 0, deleted = 0;
	while (i < size()) {
		if (predFun(_ptr[i])) {
			extract(i);
			++deleted;
		} else {
			++i;
		}
	}
	return deleted;
}

template<typename T>
template<typename F>
size_t lib::Vec<T>::find_if(F &&predFun) const {
	return VecVw{*this}.find_if(fwd<F>(predFun));
}

template<typename T>
template<typename F>
lib::Vec<T>& lib::Vec<T>::sort(F &&cmpFun) {
	if (size() > 1)
		_quicksort(0, size(), cmpFun);
	return *this;
}

template<typename T>
template<typename F>
void lib::Vec<T>::_quicksort(size_t first, size_t last, F &&cmpFun) {
	if (last - first <= 1)
		return;

	const size_t pivotIndex = first + (last - first) / 2; // move the middle element to the end
	swap(_ptr[pivotIndex], _ptr[last - 1]);
	const T &pivot = _ptr[last - 1]; // the pivot now lives here and is never touched during the partition loop
	size_t store = first;

	for (size_t i = first; i < last - 1; ++i) {
		if (cmpFun(_ptr[i], pivot)) {
			swap(_ptr[i], _ptr[store]);
			++store;
		}
	}
	swap(_ptr[store], _ptr[last - 1]); // put pivot between the two partitions

	// [first, store)  < pivot
	// [store]           pivot
	// (store, last)  >= pivot

	_quicksort(first, store, cmpFun);
	_quicksort(store + 1, last, cmpFun);
}


template<typename T>
constexpr bool lib::VecVw<T>::operator==(const VecVw &other) const {
	if (size() != other.size())
		return false;
	for (size_t i = 0; i < other.size(); ++i) {
		if (_ptr[i] != other._ptr[i])
			return false;
	}
	return true;
}

template<typename T>
constexpr size_t lib::VecVw<T>::find(const T &elem) const {
	for (size_t i = 0; i < size(); ++i) {
		if (_ptr[i] == elem)
			return i;
	}
	return NPOS;
}

template<typename T>
constexpr lib::VecVw<T> lib::VecVw<T>::sub(size_t offset, size_t nElems) const {
	return VecVw{ptr() + offset,
		nElems == NPOS
			? (size() - min(offset, size()))
			: min(nElems, size() - min(offset, size())) };
}

template<typename T>
template<typename F>
size_t lib::VecVw<T>::find_if(F &&predFun) const {
	for (size_t i = 0; i < size(); ++i) {
		if (predFun(_ptr[i]))
			return i;
	}
	return NPOS;
}
