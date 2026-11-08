#pragma once
#include "str.hpp"

namespace lib {

	/// Manages a file HANDLE.
	class File final {
	public:
		~File() { close(); }
		constexpr explicit File(HANDLE hFile = nullptr) : _hFile{hFile} { }
		constexpr File(File &&other)                    : _hFile{other._hFile} { other._hFile = nullptr; }

		File& operator=(File &&other);

		[[nodiscard]] constexpr HANDLE hfile() const { return _hFile; }
		Res<void> close();
		[[nodiscard]] HANDLE leak();
		Res<void> open_read_only(StrVw filePath);
		Res<void> open_rw(StrVw filePath);
		[[nodiscard]] Res<Vec<BYTE>> read(size_t numBytes = NPOS);
		[[nodiscard]] Res<Vec<Str>> read_lines();
		[[nodiscard]] Res<Str> read_str();
		[[nodiscard]] Res<size_t> size() const;
		[[nodiscard]] Res<FILETIME> time_created() const;
		[[nodiscard]] Res<FILETIME> time_last_write() const;
		Res<void> truncate();
		Res<size_t> write(VecVw<BYTE> data);

	private:
		HANDLE _hFile;
	};

	/// Manages a memory-mapped file.
	class FileMap final {
	public:
		constexpr FileMap()
			: _file{}, _hFileMap{nullptr}, _baseAddr{nullptr}, _sz{0} { }
		constexpr FileMap(FileMap &&other)
			: _file{move(other._file)}, _hFileMap{other._hFileMap}, _baseAddr{other._baseAddr}, _sz{other._sz} { }

		FileMap& operator=(FileMap &&other);

		Res<void> close();
		Res<void> open_read_only(StrVw filePath);
		[[nodiscard]] VecVw<BYTE> view() const      { return VecVw<BYTE>{static_cast<BYTE*>(_baseAddr), _sz}; }
		[[nodiscard]] constexpr size_t size() const { return _sz; }

	private:
		File _file;
		HANDLE _hFileMap;
		LPVOID _baseAddr;
		size_t _sz;
	};

	/// Enumerates the files/folders within a folder, non-recursively.
	class DirEnumFlat final {
	public:
		/// DirEnumFlat iterator.
		class Iter final {
		public:
			Iter(DirEnumFlat &owner, bool alive)
				: _owner{owner}, _alive{alive} { if (alive) _alive = _owner.next(); }

			[[nodiscard]] constexpr bool operator==(const Iter &other) const { return _alive == other._alive; }
			[[nodiscard]] constexpr const Res<Str>& operator*() const        { return _owner.cur_path(); }
			Iter& operator++()                                               { _alive = _owner.next(); return *this; }
		private:
			DirEnumFlat &_owner;
			bool _alive;
		};

		~DirEnumFlat() { reset(); }
		explicit DirEnumFlat(StrVw dirPath)
			: _dirPath{dirPath}, _hFind{nullptr}, _wfd{}, _curPath{make_ok<Str>()} { }

		[[nodiscard]] constexpr const Res<Str>& cur_path() const { return _curPath; }
		[[nodiscard]] bool next();
		[[nodiscard]] Res<Vec<Str>> to_vec();
		void reset();
		[[nodiscard]] Iter begin() { return Iter{*this, true}; }
		[[nodiscard]] Iter end()   { return Iter{*this, false}; }
	private:
		Str _dirPath;
		HANDLE _hFind;
		WIN32_FIND_DATAW _wfd;
		Res<Str> _curPath;
	};

	/// Enumerates the files within a folder, recursively.
	class DirEnumRecursive final {
	public:
		/// DirEnumRecursive iterator.
		class Iter final {
		public:
			Iter(DirEnumRecursive &owner, bool alive)
				: _owner{owner}, _alive{alive} { if (alive) _alive = _owner.next(); }

			[[nodiscard]] constexpr bool operator==(const Iter &other) const { return _alive == other._alive; }
			[[nodiscard]] constexpr const Res<Str>& operator*() const        { return _owner.cur_path(); }
			Iter& operator++()                                               { _alive = _owner.next(); return *this; }
		private:
			DirEnumRecursive &_owner;
			bool _alive;
		};

		~DirEnumRecursive() { reset(); }
		explicit DirEnumRecursive(StrVw dirPath)
			: _flat{dirPath}, _pDeep{} { }

		[[nodiscard]] constexpr const Res<Str>& cur_path() const { return _pDeep.ptr() ? _pDeep->cur_path() : _flat.cur_path(); }
		[[nodiscard]] bool next();
		[[nodiscard]] Res<Vec<Str>> to_vec();
		void reset();
		[[nodiscard]] Iter begin() { return Iter{*this, true}; }
		[[nodiscard]] Iter end()   { return Iter{*this, false}; }
	private:
		DirEnumFlat _flat;
		Ptr<DirEnumRecursive> _pDeep;
	};

	/// Manages an INI file.
	struct IniFile final {
		/// An entry of a Section of an IniFile.
		struct Entry final {
			Str key{}, val{};
		};
		/// A section of an IniFile.
		struct Section final {
			Str name{};
			Vec<Entry> entries{};

			[[nodiscard]] const Entry* entry_ptr(StrVw keyName) const;
			[[nodiscard]] Entry* entry_ptr(StrVw keyName) { return const_cast<Entry*>(as_const(*this).entry_ptr(keyName)); }
			[[nodiscard]] const Str* val_ptr(StrVw keyName) const;
			[[nodiscard]] Str* val_ptr(StrVw keyName)     { return const_cast<Str*>(as_const(*this).val_ptr(keyName)); }
		};

		Vec<Section> sections{};
		Str iniPath{};

		Res<void> load(StrVw filePath);
		Res<void> save(StrVw lineBreak = L"\r\n") const;
		Res<void> save_as(StrVw newIniPath, StrVw lineBreak = L"\r\n");

		[[nodiscard]] const Section* section_ptr(StrVw sectionName) const;
		[[nodiscard]] Section* section_ptr(StrVw sectionName)            { return const_cast<Section*>(as_const(*this).section_ptr(sectionName)); }
		[[nodiscard]] const Entry* entry_ptr(StrVw sectionName, StrVw keyName) const;
		[[nodiscard]] Entry* entry_ptr(StrVw sectionName, StrVw keyName) { return const_cast<Entry*>(as_const(*this).entry_ptr(sectionName, keyName)); }
		[[nodiscard]] const Str* val_ptr(StrVw sectionName, StrVw keyName) const;
		[[nodiscard]] Str* val_ptr(StrVw sectionName, StrVw keyName)     { return const_cast<Str*>(as_const(*this).val_ptr(sectionName, keyName)); }
	};

	/// Version information from the EXE.
	struct VersionInfo final {
	public:
		WORD version[4]{};
		Str comments{};
		Str companyName{};
		Str fileDescription{};
		Str fileVersion{};
		Str internalName{};
		Str legalCopyright{};
		Str legalTrademarks{};
		Str originalFilename{};
		Str productName{};
		Str productVersion{};
		Str privateBuild{};
		Str specialBuild{};

		Res<void> load();
		Res<void> load(StrVw exePath);
	};

}

/// File utilities.
namespace lib::file {

	[[nodiscard]] Str dir_from(StrVw filePath);
	[[nodiscard]] Str exe_dir();
	[[nodiscard]] bool exists(StrVw filePath);
	[[nodiscard]] Str filename_from(StrVw filePath);
	[[nodiscard]] bool is_dir(StrVw filePath);
	[[nodiscard]] Res<Vec<BYTE>> read(StrVw filePath);
	[[nodiscard]] Res<Vec<Str>> read_lines(StrVw filePath);
	[[nodiscard]] Res<Str> read_str(StrVw filePath);
	[[nodiscard]] Str remove_ext(StrVw filePath);
	[[nodiscard]] Res<size_t> size(StrVw filePath);
	[[nodiscard]] Res<FILETIME> time_created(StrVw filePath);
	[[nodiscard]] Res<FILETIME> time_last_write(StrVw filePath);
	Res<size_t> write(StrVw filePath, VecVw<BYTE> data);
	Res<size_t> write_str_utf8(StrVw filePath, StrVw s, bool writeBom = false);

}
