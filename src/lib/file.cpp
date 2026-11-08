#include "file.hpp"
using namespace lib;

#ifdef _MSC_VER
#pragma comment(lib, "version.lib")
#endif

File& File::operator=(File &&other) {
	close();
	swap(_hFile, other._hFile);
	return *this;
}

Res<void> File::close() {
	if (_hFile) {
		BOOL b = CloseHandle(_hFile);
		_hFile = nullptr;
		if (!b) [[unlikely]] {
			return make_err<void>(str::fmt_err(GetLastError(), true));
		}
	}
	return make_ok<void>();
}

HANDLE File::leak() {
	HANDLE h = _hFile;
	_hFile = nullptr;
	return h;
}

Res<void> File::open_read_only(StrVw filePath) {
	close();
	_hFile = CreateFileW(filePath.ptr(), GENERIC_READ,
		FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (!_hFile || _hFile == INVALID_HANDLE_VALUE) [[unlikely]] {
		_hFile = nullptr;
		return make_err<void>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<void>();
}

Res<void> File::open_rw(StrVw filePath) {
	close();
	_hFile = CreateFileW(filePath.ptr(), GENERIC_READ | GENERIC_WRITE,
		0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (!_hFile || _hFile == INVALID_HANDLE_VALUE) [[unlikely]] {
		_hFile = nullptr;
		return make_err<void>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<void>();
}

Res<Vec<BYTE>> File::read(size_t numBytes) {
	Res<size_t> szFile = size();
	if (!szFile) [[unlikely]] {
		return szFile.map_err<Vec<BYTE>>();
	}

	Vec<BYTE> buf{};
	buf.resize(min(numBytes, szFile.ok_ref()), 0x00);

	DWORD read = 0;
	if (!ReadFile(_hFile, buf.ptr(), static_cast<DWORD>(buf.size()), &read, nullptr)) [[unlikely]] {
		return make_err<Vec<BYTE>>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<Vec<BYTE>>(move(buf));
}

Res<Vec<Str>> File::read_lines() {
	Res<Str> res = read_str();
	if (!res) [[unlikely]] {
		return res.map_err<Vec<Str>>();
	}
	return res.map_move<Vec<Str>>([](Str &&s) -> Vec<Str> { return s.split_lines(); });
}

Res<Str> File::read_str() {
	Res<Vec<BYTE>> res = read();
	if (!res) [[unlikely]] {
		return res.map_err<Str>();
	}
	return str::parse(res.ok_ref());
}

Res<size_t> File::size() const {
	LARGE_INTEGER sz{};
	if (!GetFileSizeEx(_hFile, &sz)) [[unlikely]] {
		return make_err<size_t>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<size_t>(sz.QuadPart);
}

Res<FILETIME> File::time_created() const {
	FILETIME ftUtc{}, ftLocal{};
	if (!GetFileTime(_hFile, &ftUtc, nullptr, nullptr)) [[unlikely]] {
		return make_err<FILETIME>(str::fmt_err(GetLastError(), true));
	}
	FileTimeToLocalFileTime(&ftUtc, &ftLocal);
	return make_ok<FILETIME>(ftLocal);
}

Res<FILETIME> File::time_last_write() const {
	FILETIME ftUtc{}, ftLocal{};
	if (!GetFileTime(_hFile, nullptr, nullptr, &ftUtc)) [[unlikely]] {
		return make_err<FILETIME>(str::fmt_err(GetLastError(), true));
	}
	FileTimeToLocalFileTime(&ftUtc, &ftLocal);
	return make_ok<FILETIME>(ftLocal);
}

Res<void> File::truncate() {
	LARGE_INTEGER off{}; // zero
	if (!SetFilePointerEx(_hFile, off, nullptr, FILE_BEGIN)) [[unlikely]] {
		return make_err<void>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<void>();
}

Res<size_t> File::write(VecVw<BYTE> data) {
	DWORD written = 0;
	if (!WriteFile(_hFile, data.ptr(), static_cast<DWORD>(data.size()), &written, nullptr)) [[unlikely]] {
		return make_err<size_t>(str::fmt_err(GetLastError(), true));
	}
	return make_ok<size_t>(written);
}


FileMap& FileMap::operator=(FileMap &&other) {
	close();
	swap(_sz, other._sz);
	swap(_baseAddr, other._baseAddr);
	swap(_hFileMap, other._hFileMap);
	swap(_file, other._file);
	return *this;
}

Res<void> FileMap::close() {
	BOOL bAddr = TRUE, bMap = TRUE;
	DWORD eAddr = 0, eMap = 0;
	_sz = 0;

	if (_baseAddr) {
		bAddr = UnmapViewOfFile(_baseAddr);
		eAddr = GetLastError();
		_baseAddr = nullptr;
	}
	if (_hFileMap) {
		bMap = CloseHandle(_hFileMap);
		eMap = GetLastError();
		_hFileMap = nullptr;
	}
	Res<void> resFile = _file.close();

	if (!bAddr) [[unlikely]] {
		return make_err<void>(str::fmt_err(eAddr, true));
	} else if (!bMap) [[unlikely]] {
		return make_err<void>(str::fmt_err(eMap, true));
	}
	return resFile;
}

Res<void> FileMap::open_read_only(StrVw filePath) {
	close();

	if (Res<void> res = _file.open_read_only(filePath); !res) [[unlikely]] {
		return res;
	}

	if (_hFileMap = CreateFileMappingW(_file.hfile(), nullptr, PAGE_READONLY, 0, 0, nullptr); !_hFileMap) [[unlikely]] {
		DWORD err = GetLastError();
		close();
		return make_err<void>(str::fmt_err(err, true));
	}

	if (_baseAddr = MapViewOfFile(_hFileMap, FILE_MAP_READ, 0, 0, 0); !_baseAddr) [[unlikely]] {
		DWORD err = GetLastError();
		close();
		return make_err<void>(str::fmt_err(err, true));
	}

	if (Res<size_t> resSz = _file.size(); !resSz) [[unlikely]] {
		close();
		return resSz.map_err<void>();
	} else [[likely]] {
		_sz = resSz.ok_move();
	}

	return lib::make_ok<void>();
}


bool DirEnumFlat::next() {
	if (!_curPath) [[unlikely]] {
		return false;
	}
	Str &curPathStr = _curPath.ok_ref();

	if (!_hFind) { // first call?
		if (_dirPath.is_empty()) [[unlikely]] {
			return false; // nothing to search
		}

		Str syscallPath{}; // will be used in FindFirstFileW(), ends in "\\*"
		syscallPath.buf_reserve(_dirPath.len() + 2 + 1);
		syscallPath = _dirPath;
		if (syscallPath.last() != L'\\')
			syscallPath.append(L'\\');

		curPathStr.buf_reserve(MAX_PATH); // arbitrary, used to return current path to caller, ends in "\\"
		curPathStr = syscallPath;

		syscallPath.append(L'*'); // required to Find calls

		_hFind = FindFirstFileW(syscallPath.ptr(), &_wfd);
		if (_hFind == INVALID_HANDLE_VALUE) [[unlikely]] {
			const DWORD err = GetLastError();
			if (err == ERROR_FILE_NOT_FOUND) [[likely]] { // no files found
				return false;
			} else [[unlikely]] {
				_curPath = make_err<Str>(L"FindFirstFile failed.\n" + str::fmt_err(err, true));
				return true;
			}
		}
	} else {
		if (BOOL ok = FindNextFileW(_hFind, &_wfd); !ok) [[unlikely]] {
			const DWORD err = GetLastError();
			if (err == ERROR_NO_MORE_FILES) [[likely]] { // no further files found
				_curPath = make_ok<Str>();
				return false;
			} else [[unlikely]] {
				_curPath = make_err<Str>(L"FindNextFile failed.\n" + str::fmt_err(err, true));
				return true;
			}
		}
		curPathStr.truncate(curPathStr.rfind(L'\\') + 1); // remove file name, now ends in "\\" again
	}

	StrVw foundFileName = _wfd.cFileName;
	if (foundFileName == L"." || foundFileName == L"..") { // skip these
		return next();
	}

	curPathStr.append(foundFileName);
	return true; // keep going
}

Res<Vec<Str>> DirEnumFlat::to_vec() {
	const size_t ALLOCN = 20; // arbitrary
	Vec<Str> paths{};

	while (next()) {
		if (!cur_path()) [[unlikely]] { // error
			return make_err<Vec<Str>>(cur_path().err_ref());
		}
		if (paths.size() == paths.cap())
			paths.reserve(paths.size() + ALLOCN); // alloc in chunks
		paths.append(cur_path().ok_ref());
	}
	return make_ok<Vec<Str>>(move(paths));
}

void DirEnumFlat::reset() {
	if (_hFind) {
		FindClose(_hFind);
		_hFind = nullptr;
	}
	_wfd = {};
	_curPath = make_ok<Str>();
}


bool DirEnumRecursive::next() {
	if (_pDeep.ptr()) {
		if (!_pDeep->next()) { // no more files
			_pDeep.free();
			return next(); // will go up
		}
		return true;
	} else {
		if (!_flat.next()) { // no more files
			return false;
		} else if (!_flat.cur_path()) [[unlikely]] { // error
			return true;
		} else if (file::is_dir(_flat.cur_path().ok_ref())) {
			_pDeep = make_ptr<DirEnumRecursive>(_flat.cur_path().ok_ref());
			return next(); // will go down
		}
		return true;
	}
}

Res<Vec<Str>> DirEnumRecursive::to_vec() {
	const size_t ALLOCN = 40; // arbitrary
	Vec<Str> paths{};

	while (next()) {
		if (!cur_path()) [[unlikely]] { // error
			return make_err<Vec<Str>>(cur_path().err_ref());
		}
		if (paths.size() == paths.cap())
			paths.reserve(paths.size() + ALLOCN); // alloc in chunks
		paths.append(cur_path().ok_ref());
	}
	return make_ok<Vec<Str>>(move(paths));
}

void DirEnumRecursive::reset() {
	if (_pDeep.ptr())
		_pDeep.free();
	_flat.reset();
}


const IniFile::Entry* IniFile::Section::entry_ptr(StrVw keyName) const {
	for (auto &&entry : entries) {
		if (entry.key == keyName)
			return &entry;
	}
	return nullptr;
}

const Str* IniFile::Section::val_ptr(StrVw keyName) const {
	const Entry *pEntry = entry_ptr(keyName);
	return pEntry ? &pEntry->val : nullptr;
}

Res<void> IniFile::load(StrVw filePath) {
	Res<Vec<Str>> lines = file::read_lines(filePath);
	if (!lines) [[unlikely]] {
		return lines.map_err<void>();
	}

	Section curSection{};
	for (auto &&line : lines.ok_ref()) {
		line.trim_spaces();
		if (line.is_empty() || line[0] == L'#' || line[0] == L';')
			continue; // skip blank and comment

		if (line[0] == L'[' && line.last() == L']') { // [section] ?
			if (!curSection.name.is_empty())
				sections.append(move(curSection));
			curSection.name = line.substr(1, line.len() - 2); // begin new section
		} else if (!curSection.name.is_empty()) {
			Vec<Str> keyVal = line.split(L"=", 2);
			curSection.entries.append(Entry{move(keyVal[0]), move(keyVal[1])}); // new entry
		}
	}

	if (!curSection.name.is_empty()) // for the last section
		sections.append(move(curSection));

	iniPath = filePath; // store path
	return make_ok<void>();
}

static [[nodiscard]] Vec<BYTE> ini_serialize(const Vec<IniFile::Section> &sections, StrVw lineBreak) {
	size_t sz = 0;
	for (auto &&sec : sections) { // 1st pass counts size
		sz += 1 + sec.name.len() + 1 + lineBreak.len();
		for (auto &&kv : sec.entries)
			sz += kv.key.len() + 1 + kv.val.len() + lineBreak.len();
		sz += lineBreak.len();
	}

	Str outBuf{};
	outBuf.buf_reserve(sz);

	for (auto &&sec : sections) { // 2nd pass copies to buffer
		outBuf.append(L'[')
			.append(sec.name)
			.append(L']')
			.append(lineBreak);

		for (auto &&kv : sec.entries) {
			outBuf.append(kv.key)
				.append(L'=')
				.append(kv.val)
				.append(lineBreak);
		}

		outBuf.append(lineBreak);
	}
	outBuf.truncate(outBuf.len() - lineBreak.len()); // remove last double line break
	return outBuf.to_utf8_blob(false);
}

Res<void> IniFile::save(StrVw lineBreak) const {
	if (iniPath.is_empty()) [[unlikely]] {
		return make_err<void>(L"INI path not defined.");
	}

	Res<size_t> written = file::write(iniPath, ini_serialize(sections, lineBreak));
	if (!written) [[unlikely]] {
		return written.map_err<void>();
	}

	return make_ok<void>();
}

Res<void> IniFile::save_as(StrVw newIniPath, StrVw lineBreak) {
	if (newIniPath.is_empty()) [[unlikely]] {
		return make_err<void>(L"Invalid new INI path.");
	}

	Res<size_t> written = file::write(newIniPath, ini_serialize(sections, lineBreak));
	if (!written) [[unlikely]] {
		return written.map_err<void>();
	}

	iniPath = newIniPath; // store
	return make_ok<void>();
}

const IniFile::Section* IniFile::section_ptr(StrVw sectionName) const {
	for (auto &&section : sections) {
		if (section.name == sectionName)
			return &section;
	}
	return nullptr;
}

const IniFile::Entry* IniFile::entry_ptr(StrVw sectionName, StrVw keyName) const {
	const Section* pSection = section_ptr(sectionName);
	return pSection ? pSection->entry_ptr(keyName) : nullptr;
}

const Str* IniFile::val_ptr(StrVw sectionName, StrVw keyName) const {
	const Entry* entry = entry_ptr(sectionName, keyName);
	return entry ? &entry->val : nullptr;
}


Res<void> VersionInfo::load() {
	WCHAR exePath[MAX_PATH]{};
	GetModuleFileNameW(nullptr, exePath, ARRAYSIZE(exePath));
	return load(exePath);
}

Res<void> VersionInfo::load(StrVw exePath) {
	const DWORD sz = GetFileVersionInfoSizeW(exePath.ptr(), nullptr);
	if (!sz) [[unlikely]] {
		return make_err<void>(L"GetFileVersionInfoSize failed.\n" + str::fmt_err(GetLastError(), true));
	}

	Vec<BYTE> data{};
	data.resize(sz, 0x00);
	if (BOOL ok = GetFileVersionInfoW(exePath.ptr(), 0, sz, data.ptr()); !ok) [[unlikely]] {
		return make_err<void>(L"GetFileVersionInfo failed.\n" + str::fmt_err(GetLastError(), true));
	}

	VS_FIXEDFILEINFO *pVsffi = nullptr;
	if (BOOL ok = VerQueryValueW(data.ptr(), L"\\", reinterpret_cast<void**>(&pVsffi), nullptr); !ok) [[unlikely]] {
		return make_err<void>(L"VerQueryValue failed.\n" + str::fmt_err(GetLastError(), true));
	}
	version[0] = HIWORD(pVsffi->dwFileVersionMS);
	version[1] = LOWORD(pVsffi->dwFileVersionMS);
	version[2] = HIWORD(pVsffi->dwFileVersionLS);
	version[3] = LOWORD(pVsffi->dwFileVersionLS);

	struct Block final {
		LANGID langId = 0;
		WORD   codePage = 0;
	};
	Block *pBlock = nullptr;
	VerQueryValueW(data.ptr(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&pBlock), nullptr);

	Pair<const WCHAR*, Str*> keysVals[] = {
		{L"Comments",         &comments},
		{L"CompanyName",      &companyName},
		{L"FileDescription",  &fileDescription},
		{L"FileVersion",      &fileVersion},
		{L"InternalName",     &internalName},
		{L"LegalCopyright",   &legalCopyright},
		{L"LegalTrademarks",  &legalTrademarks},
		{L"OriginalFilename", &originalFilename},
		{L"ProductName",      &productName},
		{L"ProductVersion",   &productVersion},
		{L"PrivateBuild",     &privateBuild},
		{L"SpecialBuild",     &specialBuild},
	};
	for (auto [key, pVal] : keysVals) {
		const Str f = str::fmt(L"\\StringFileInfo\\%04x%04x\\%s", pBlock->langId, pBlock->codePage, key);
		WCHAR *pStr = nullptr;
		VerQueryValueW(data.ptr(), f.ptr(), reinterpret_cast<void**>(&pStr), nullptr);
		if (pStr)
			*pVal = pStr;
	}

	return make_ok<void>();
}


Str file::dir_from(StrVw filePath) {
	if (filePath.is_empty()) [[unlikely]] {
		return {};
	}
	const size_t slashIdx = filePath.rfind(L'\\');
	if (slashIdx == NPOS) [[unlikely]] {
		return {}; // the whole string is the filename
	}
	return filePath.substr(0, slashIdx); // won't include trailing backslash
}

Str file::exe_dir() {
	WCHAR buf[MAX_PATH]{};
	GetModuleFileNameW(nullptr, buf, ARRAYSIZE(buf));
	Str theDir = dir_from(buf);
#ifdef _DEBUG
	theDir = dir_from(theDir); // in debug mode, go up another dir level
#endif
	return theDir;
}

bool file::exists(StrVw filePath) {
	return GetFileAttributesW(filePath.ptr()) != INVALID_FILE_ATTRIBUTES;
}

Str file::filename_from(StrVw filePath) {
	if (filePath.is_empty()) [[unlikely]] {
		return {};
	}
	const size_t slashIdx = filePath.rfind(L'\\');
	if (slashIdx == NPOS) [[unlikely]] {
		return Str{filePath}; // the whole string is the filename
	}
	return filePath.substr(slashIdx + 1);
}

bool file::is_dir(StrVw filePath) {
	const DWORD attrs = GetFileAttributesW(filePath.ptr());
	return attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY);
}

Res<Vec<BYTE>> file::read(StrVw filePath) {
	File f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<Vec<BYTE>>();
	}
	return f.read();
}

Res<Vec<Str>> file::read_lines(StrVw filePath) {
	Res<Str> text = file::read_str(filePath);
	if (!text) [[unlikely]] {
		return text.map_err<Vec<Str>>();
	}
	return make_ok<Vec<Str>>(text.ok_ref().split_lines());
}

Res<Str> file::read_str(StrVw filePath) {
	FileMap f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<Str>();
	}
	return str::parse(f.view());
}

Str file::remove_ext(StrVw filePath) {
	Str path2{filePath};
	if (size_t dotPos = path2.rfind(L'.'); dotPos != NPOS) [[likely]] {
		path2.truncate(dotPos);
	}
	return path2;
}

Res<size_t> file::size(StrVw filePath) {
	File f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<size_t>();
	}
	return f.size();
}

Res<FILETIME> file::time_created(StrVw filePath) {
	File f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<FILETIME>();
	}
	return f.time_created();
}

Res<FILETIME> file::time_last_write(StrVw filePath) {
	File f{};
	if (Res<void> res = f.open_read_only(filePath); !res) [[unlikely]] {
		return res.map_err<FILETIME>();
	}
	return f.time_last_write();
}

Res<size_t> file::write(StrVw filePath, VecVw<BYTE> data) {
	File f{};
	if (Res<void> res = f.open_rw(filePath); !res) [[unlikely]] {
		return res.map_err<size_t>();
	}
	return f.write(data);
}

Res<size_t> file::write_str_utf8(StrVw filePath, StrVw s, bool writeBom) {
	return file::write(filePath, s.to_utf8_blob(writeBom));
}
