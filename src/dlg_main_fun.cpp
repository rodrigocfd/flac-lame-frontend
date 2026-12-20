#include <memory>
#include "dlg_main.hpp"
using std::optional;
using std::vector;
using std::wstring;
namespace file = wd::file;
namespace path = wd::path;
namespace str = wd::str;
namespace ui = wd::ui;

void DlgMain::set_initial_number_of_threads() {
	SYSTEM_INFO si{};
	GetSystemInfo(&si);

	_cmbNumThreads.add(std::to_wstring(1)); // minimum 1
	for (size_t i = 2; i <= si.dwNumberOfProcessors; i += 2)
		_cmbNumThreads.add(std::to_wstring(i));

	_cmbNumThreads.select(_cmbNumThreads.count() - 1); // last is the default
}

optional<wd::IniFile> DlgMain::try_load_ini() const {
	wstring iniPath = path::exe_dir() + L"\\flac-lame-frontend.ini";
	wd::IniFile ini{};
	if (auto res = ini.load(iniPath); !res) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed", str::fmt(L"INI loading failed:\n%s\n\n%s", iniPath, res.error()));
		return std::nullopt;
	}
	return ini;
}

bool DlgMain::update_ui_with_ini() {
	optional<wd::IniFile> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return false;
	}
	const wd::IniFile ini = std::move(*optIni);

	wd::StrView sectionName{L"UiSettings"};
	const wd::IniFile::Section *pUiSettings = ini.section_ptr(sectionName);
	if (!pUiSettings) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed",
			str::fmt(L"INI loading failed:\n%s\nSection [%s] not found.", ini.ini_path(), sectionName));
		return false;
	}

	UINT idxTarget  = std::stoul(*pUiSettings->val_ptr(L"target"));
	UINT idxMp3Enc  = std::stoul(*pUiSettings->val_ptr(L"mp3enc"));
	UINT idxCbr     = std::stoul(*pUiSettings->val_ptr(L"cbr"));
	UINT idxVbr     = std::stoul(*pUiSettings->val_ptr(L"vbr"));
	UINT idxFlacLvl = std::stoul(*pUiSettings->val_ptr(L"flaclvl"));
	UINT bDelOrig   = std::stoul(*pUiSettings->val_ptr(L"delorig"));

	_cmbCbr.select(idxCbr);
	_cmbVbr.select(idxVbr);
	_cmbFlac.select(idxFlacLvl);

	switch (idxMp3Enc) {
		case 0: _radCbr.set_check_and_trigger(true); break;
		case 1: _radVbr.set_check_and_trigger(true);
	}
	switch (idxTarget) {
		case 0: _radMp3.set_check_and_trigger(true); break;
		case 1: _radFlac.set_check_and_trigger(true); break;
		case 2: _radWav.set_check_and_trigger(true);
	}

	_chkDelSrc.set_check(bDelOrig);
	return true;
}

void DlgMain::save_ui_to_ini() const {
	optional<wd::IniFile> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return;
	}
	wd::IniFile ini = std::move(*optIni);

	wd::StrView sectionName{L"UiSettings"};
	wd::IniFile::Section *pUiSettings = ini.section_ptr(sectionName);
	if (!pUiSettings) [[unlikely]] {
		ui::msg_err(this, L"INI saving failed",
			str::fmt(L"INI saving failed:\n%s\nSection [%s] not found.", ini.ini_path(), sectionName));
		return;
	}

	UINT idxTarget = 0;
	if (_radFlac.is_checked()) idxTarget = 1;
		else if (_radWav.is_checked()) idxTarget = 2;
	*pUiSettings->val_ptr(L"target") = std::to_wstring(idxTarget);

	UINT idxMp3Enc = 0;
	if (_radVbr.is_checked()) idxMp3Enc = 1;
	*pUiSettings->val_ptr(L"mp3enc") = std::to_wstring(idxMp3Enc);

	*pUiSettings->val_ptr(L"cbr") = std::to_wstring(_cmbCbr.selected_index());
	*pUiSettings->val_ptr(L"vbr") = std::to_wstring(_cmbVbr.selected_index());
	*pUiSettings->val_ptr(L"flaclvl") = std::to_wstring(_cmbFlac.selected_index());
	*pUiSettings->val_ptr(L"delorig") = std::to_wstring(_chkDelSrc.is_checked() ? 1 : 0);

	if (auto res = ini.save(); !res) [[unlikely]] {
		ui::msg_err(this, L"INI saving failed",
			str::fmt(L"INI saving failed:\n%s\n\n%s", ini.ini_path(), str::fmt_err(res.error(), true)) );
	}
}

void DlgMain::menu_open_files() {
	const vector<wstring> files = ui::file_open_multi(this,
		L"MP3, FLAC and WAV files|*.mp3;*.flac;*.wav|"
		L"MP3 files |*.mp3 |"
		L"FLAC files|*.flac|"
		L"WAV files |*.wav |"
		L"All files |*.*"
	);
	if (!files.empty()) {
		for (auto &&filePath : files)
			add_file_to_list(filePath);
		update_file_count();
		sort_list_files();
	}
}

void DlgMain::menu_rem_selected() {
	_lstFiles.item_remove_selected();
	update_file_count();
}

void DlgMain::btn_dest() {
	const wstring newFolder = ui::folder_open(this);
	if (!newFolder.empty())
		_txtDest.set_text(newFolder);
}

void DlgMain::rad_click() const {
	enable_ctrls(_radMp3.is_checked(), {id::RAD_CBR, id::CMB_CBR, id::RAD_VBR, id::CMB_VBR});
	enable_ctrls(_radFlac.is_checked(), {id::LBL_LEVEL, id::CMB_FLAC});
	enable_ctrls(_radMp3.is_checked() && _radCbr.is_checked(), {id::CMB_CBR});
	enable_ctrls(_radMp3.is_checked() && _radVbr.is_checked(), {id::CMB_VBR});
}

void DlgMain::btn_run() {
	vector<wstring> badFiles{};
	size_t count = _lstFiles.item_count();
	for (size_t i = 0; i < count; ++i) {
		wstring filePath = _lstFiles.item(static_cast<int>(i)).text(0);
		if (!path::exists(filePath) || path::is_dir(filePath))
			badFiles.emplace_back(filePath);
	}
	if (!badFiles.empty()) [[unlikely]] {
		wstring bigBuf = L"Invalid file(s):";
		for (auto &&f : badFiles) {
			bigBuf.push_back(L'\n');
			bigBuf.append(f);
		}
		ui::msg_err(this, L"Cannot run", bigBuf);
		return;
	}

	optional<DlgRun::Opts> opts = build_run_opts();
	if (!opts) [[unlikely]] {
		return;
	}

	DlgRun dlgRun{std::move(*opts)};
	ui::run_modal_dialog(this, dlgRun);
}

void DlgMain::lst_delete_item(const NMLISTVIEW &nmlv) const {
	auto pInfo = _lstFiles.item(nmlv.iItem).data<ItemInfo*>();
	std::unique_ptr<ItemInfo> pDummy{pInfo}; // free
}

void DlgMain::lst_header_click(const NMHEADERW &nmh) {
	using Lv = ui::ListView;
	if (int newCol = nmh.iItem; newCol == _lstFilesSort.col) {
		_lstFilesSort.asc = (_lstFilesSort.asc == Lv::Sort::asc_i)
			? Lv::Sort::desc_i
			: Lv::Sort::asc_i;
	} else {
		_lstFilesSort.col = newCol;
		_lstFilesSort.asc = Lv::Sort::asc_i;
	}
	sort_list_files();
}

void DlgMain::add_file_to_list(wd::StrView filePath) {
	auto resSzBytes = file::size(filePath);
	if (!resSzBytes) [[unlikely]] {
		ui::msg_err(this, L"Loading failed",
			str::fmt(L"Failed to read size of:%s\n\n%s", filePath, resSzBytes.error()) );
		return;
	}
	const wstring strBytes = str::fmt_bytes(*resSzBytes);

	if (ui::ListView::Item item = _lstFiles.item_find(filePath, 0); item.is_valid()) { // item already present
		item.set_text(1, strBytes);
		item.data<ItemInfo*>()->size = *resSzBytes;
	} else {
		int ico = -1;
		if (str::ends_with_i(filePath, L".mp3")) ico = 0;
			else if (str::ends_with_i(filePath, L".flac")) ico = 1;
			else if (str::ends_with_i(filePath, L".wav")) ico = 2;
			else return; // don't add invalid file; should never happen

		ui::ListView::Item newItem = _lstFiles.item_add(filePath, ico);
		newItem.set_text(1, strBytes);
		auto pInfo = std::make_unique<ItemInfo>(*resSzBytes);
		newItem.set_data(pInfo.release()); // freed in LVN_DELETEITEM
	}
}

void DlgMain::update_file_count() {
	if (size_t numFiles = _lstFiles.item_count(); numFiles) {
		_btnRun.set_text(str::fmt(L"&Run (%u)", numFiles)).enable(true);
		_lstFiles.col(0).set_width_to_fill();
	} else {
		_btnRun.set_text(L"&Run").enable(false);
	}
}

void DlgMain::sort_list_files() {
	if (_lstFilesSort.col == 0) {
		_lstFiles.item_sort({ {_lstFilesSort.col, _lstFilesSort.asc} });
	} else {
		using Lv = ui::ListView;
		bool isAsc = _lstFilesSort.asc == Lv::Sort::asc_i;
		_lstFiles.item_sort([isAsc](Lv::Item a, Lv::Item b) -> int {
			ItemInfo *pInfoA = a.data<ItemInfo*>();
			ItemInfo *pInfoB = b.data<ItemInfo*>();
			return isAsc
				? static_cast<int>(pInfoA->size) - static_cast<int>(pInfoB->size)
				: static_cast<int>(pInfoB->size) - static_cast<int>(pInfoA->size);
		});
		_lstFiles.col(0).set_arrow(Lv::Arrow::none);
		_lstFiles.col(1).set_arrow(isAsc ? Lv::Arrow::asc : Lv::Arrow::desc);
	}
}

optional<DlgRun::Opts> DlgMain::build_run_opts() const {
	optional<wd::IniFile> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return std::nullopt;
	}
	const wd::IniFile ini = std::move(*optIni);

	wd::StrView sectionName{L"Tools"};
	const wd::IniFile::Section *pTools = ini.section_ptr(sectionName);
	if (!pTools) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed",
			str::fmt(L"INI loading failed:\n%s\nSection [%s] not found.", ini.ini_path(), sectionName));
		return std::nullopt;
	}

	const wstring *pLamePath = pTools->val_ptr(L"lame");
	const wstring *pFlacPath = pTools->val_ptr(L"flac");
	const vector<wstring> files = _lstFiles.col(0).texts();

	wstring destFolder = _txtDest.text();
	str::trim_spaces(destFolder);
	if (!destFolder.empty() && !path::exists(destFolder)) [[unlikely]] {
		ui::msg_err(this, L"Invalid directory", L"Invalid destination directory:\n" + destFolder);
		_txtDest.focus();
		return std::nullopt;
	}

	DlgRun::Target target = DlgRun::Target::wav;
	const bool delSrc = _chkDelSrc.is_checked();
	const bool isVbr = _radVbr.is_checked();
	wstring quality{};
	if (_radMp3.is_checked()) {
		target = DlgRun::Target::mp3;
		quality = isVbr ? _cmbVbr.text() : _cmbCbr.text();
		quality.resize(quality.find(' ')); // first characters of chosen option are the quality setting itself
	} else if (_radFlac.is_checked()) {
		target = DlgRun::Target::flac;
		quality = _cmbFlac.text(); // text is quality setting itself
	}

	const size_t maxThreads = str::to_size_t(_cmbNumThreads.text());
	const size_t numFiles = files.size();

	DlgRun::Opts opts{
		.lamePath = *pLamePath,
		.flacPath = *pFlacPath,
		.files = std::move(files),
		.destFolder = destFolder.empty()
			? std::nullopt
			: std::make_optional<wstring>(std::move(destFolder)),
		.target = target,
		.delSrc = delSrc,
		.isVbr = isVbr,
		.quality = std::move(quality),
		.numThreads = std::min(maxThreads, numFiles),
	};
	return opts;
}
