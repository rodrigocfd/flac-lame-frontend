#include "dlg_main.hpp"
namespace str = lib::str;
namespace ui = lib::ui;
using lib::IniFile;
using lib::Opt;
using lib::Pair;
using lib::Res;
using lib::Str;
using lib::StrVw;
using lib::Vec;

void DlgMain::set_initial_number_of_threads() const {
	SYSTEM_INFO si{};
	GetSystemInfo(&si);

	_cmbNumThreads.item_add(str::parse(1)); // minimum 1
	for (size_t i = 2; i <= si.dwNumberOfProcessors; i += 2)
		_cmbNumThreads.item_add(str::parse(i));

	_cmbNumThreads.item_last().select();
}

Opt<Pair<IniFile, Str>> DlgMain::try_load_ini() const {
	Str iniPath = lib::file::exe_dir() + L"\\flac-lame-frontend.ini";
	IniFile ini{};
	if (Res<void> res = ini.load(iniPath); !res) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed", L"INI loading failed:\n" + iniPath + L"\n" + res.err_ref());
		return lib::make_opt<Pair<IniFile, Str>>();
	}
	return lib::make_opt<Pair<IniFile, Str>>(move(ini), move(iniPath));
}

bool DlgMain::update_ui_with_ini() const {
	Opt<Pair<IniFile, Str>> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return false;
	}
	const IniFile ini = lib::move(optIni.val_ref().a);
	const Str iniPath = lib::move(optIni.val_ref().b);

	StrVw sectionName{L"UiSettings"};
	const IniFile::Section *pUiSettings = ini.section_ptr(sectionName);
	if (!pUiSettings) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed",
			L"INI loading failed:\n" + iniPath + L"\nSection \"" + sectionName + L"\" not found.");
		return false;
	}

	UINT idxTarget  = pUiSettings->val_ptr(L"target")->to_uint();
	UINT idxMp3Enc  = pUiSettings->val_ptr(L"mp3enc")->to_uint();
	UINT idxCbr     = pUiSettings->val_ptr(L"cbr")->to_uint();
	UINT idxVbr     = pUiSettings->val_ptr(L"vbr")->to_uint();
	UINT idxFlacLvl = pUiSettings->val_ptr(L"flaclvl")->to_uint();
	UINT bDelOrig   = pUiSettings->val_ptr(L"delorig")->to_uint();

	_cmbCbr.item(idxCbr).select();
	_cmbVbr.item(idxVbr).select();
	_cmbFlac.item(idxFlacLvl).select();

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
	Opt<Pair<IniFile, Str>> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return;
	}
	IniFile ini = lib::move(optIni.val_ref().a);
	const Str iniPath = lib::move(optIni.val_ref().b);

	StrVw sectionName{L"UiSettings"};
	IniFile::Section *pUiSettings = ini.section_ptr(sectionName);
	if (!pUiSettings) [[unlikely]] {
		ui::msg_err(this, L"INI saving failed",
			L"INI saving failed:\n" + iniPath + L"\nSection \"" + sectionName + L"\" not found.");
		return;
	}

	UINT idxTarget = 0;
	if (_radFlac.is_checked()) idxTarget = 1;
		else if (_radWav.is_checked()) idxTarget = 2;
	*pUiSettings->val_ptr(L"target") = move(str::parse(idxTarget));

	UINT idxMp3Enc = 0;
	if (_radVbr.is_checked()) idxMp3Enc = 1;
	*pUiSettings->val_ptr(L"mp3enc") = move(str::parse(idxMp3Enc));

	*pUiSettings->val_ptr(L"cbr") = move(str::parse(_cmbCbr.item_selected().index()));
	*pUiSettings->val_ptr(L"vbr") = move(str::parse(_cmbVbr.item_selected().index()));
	*pUiSettings->val_ptr(L"flaclvl") = move(str::parse(_cmbFlac.item_selected().index()));
	*pUiSettings->val_ptr(L"delorig") = move(str::parse(_chkDelSrc.is_checked() ? 1 : 0));

	if (Res<void> res = ini.save(); !res) [[unlikely]] {
		ui::msg_err(this, L"INI saving failed", L"INI saving failed:\n" + iniPath + L"\n" + res.err_ref());
	}
}

void DlgMain::menu_open_files() const {
	const Vec<Str> files = ui::file_open_multi(this,
		L"MP3, FLAC and WAV files|*.mp3;*.flac;*.wav|"
		L"MP3 files |*.mp3 |"
		L"FLAC files|*.flac|"
		L"WAV files |*.wav |"
		L"All files |*.*"
	);
	if (!files.is_empty()) {
		for (auto &&filePath : files)
			add_file_to_list(filePath);
		update_file_count();
		sort_list_files();
	}
}

void DlgMain::menu_rem_selected() const {
	_lstFiles.item_del_selected();
	update_file_count();
}

void DlgMain::btn_dest() {
	const Str newFolder = ui::folder_open(this);
	if (!newFolder.is_empty())
		_txtDest.set_text(newFolder);
}

void DlgMain::rad_click() const {
	enable_ctrls(_radMp3.is_checked(), {id::RAD_CBR, id::CMB_CBR, id::RAD_VBR, id::CMB_VBR});
	enable_ctrls(_radFlac.is_checked(), {id::LBL_LEVEL, id::CMB_FLAC});
	enable_ctrls(_radMp3.is_checked() && _radCbr.is_checked(), {id::CMB_CBR});
	enable_ctrls(_radMp3.is_checked() && _radVbr.is_checked(), {id::CMB_VBR});
}

void DlgMain::btn_run() {
	Opt<DlgRun::Opts> opts = build_run_opts();
	if (!opts) [[unlikely]] {
		return;
	}

	DlgRun dlgRun{opts.val_move()};
	ui::run_modal_dialog(this, dlgRun);
}

void DlgMain::lst_delete_item(const NMLISTVIEW &nmlv) const {
	lib::Ptr<ItemInfo> pInfo{_lstFiles.item(nmlv.iItem).data<ItemInfo*>()}; // free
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

void DlgMain::add_file_to_list(StrVw filePath) const {
	Res<size_t> resSzBytes = lib::file::size(filePath);
	if (!resSzBytes) [[unlikely]] {
		ui::msg_err(this, L"Loading failed", L"Failed to read size of:\n" + filePath + L"\n" + resSzBytes.err_ref());
		return;
	}
	const Str strBytes = str::fmt_bytes(resSzBytes.ok_ref());

	if (ui::ListView::Item item = _lstFiles.item_find(filePath, 0); item.is_valid()) { // item already present
		item.set_text(1, strBytes);
		item.data<ItemInfo*>()->size = resSzBytes.ok_ref();
	} else {
		int ico = -1;
		if (filePath.ends_with_i(L".mp3")) ico = 0;
			else if (filePath.ends_with_i(L".flac")) ico = 1;
			else if (filePath.ends_with_i(L".wav")) ico = 2;
			else return; // don't add invalid file; should never happen

		ui::ListView::Item newItem = _lstFiles.item_add(filePath, ico);
		newItem.set_text(1, strBytes);
		lib::Ptr<ItemInfo> pInfo = lib::make_ptr<ItemInfo>(resSzBytes.ok_ref());
		newItem.set_data(pInfo.leak()); // will be freed in LVN_DELETEITEM
	}
}

void DlgMain::update_file_count() const {
	if (size_t numFiles = _lstFiles.item_count(); numFiles) {
		_btnRun.set_text(str::fmt(L"&Run (%u)", numFiles)).enable(true);
		_lstFiles.col(0).set_width_to_fill();
	} else {
		_btnRun.set_text(L"&Run").enable(false);
	}
}

void DlgMain::sort_list_files() const {
	if (_lstFilesSort.col == 0) {
		_lstFiles.sort({{_lstFilesSort.col, _lstFilesSort.asc}});
	} else {
		using Lv = ui::ListView;
		bool isAsc = _lstFilesSort.asc == Lv::Sort::asc_i;
		_lstFiles.sort([isAsc](Lv::Item a, Lv::Item b) -> int {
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

Opt<DlgRun::Opts> DlgMain::build_run_opts() const {
	Opt<Pair<IniFile, Str>> optIni = try_load_ini();
	if (!optIni) [[unlikely]] {
		return lib::make_none<DlgRun::Opts>();
	}
	const IniFile ini = lib::move(optIni.val_ref().a);
	const Str iniPath = lib::move(optIni.val_ref().b);

	StrVw sectionName{L"Tools"};
	const IniFile::Section *pTools = ini.section_ptr(sectionName);
	if (!pTools) [[unlikely]] {
		ui::msg_err(this, L"INI loading failed",
			L"INI loading failed:\n" + iniPath + L"\nSection \"" + sectionName + L"\" not found.");
		return lib::make_none<DlgRun::Opts>();
	}

	const Str *pLamePath = pTools->val_ptr(L"lame");
	const Str *pFlacPath = pTools->val_ptr(L"flac");
	const Vec<Str> files = _lstFiles.col(0).texts();

	Str destFolder = _txtDest.text();
	destFolder.trim_spaces();
	if (!destFolder.is_empty() && !lib::file::exists(destFolder)) [[unlikely]] {
		ui::msg_err(this, L"Invalid directory", L"Invalid destination directory:\n" + destFolder);
		_txtDest.focus();
		return lib::make_none<DlgRun::Opts>();
	}

	DlgRun::Target target = DlgRun::Target::wav;
	const bool delSrc = _chkDelSrc.is_checked();
	const bool isVbr = _radVbr.is_checked();
	Str quality{};
	if (_radMp3.is_checked()) {
		target = DlgRun::Target::mp3;
		quality = isVbr ? _cmbVbr.text() : _cmbCbr.text();
		quality.truncate(quality.find(' ')); // first characters of chosen option are the quality setting itself
	} else if (_radFlac.is_checked()) {
		target = DlgRun::Target::flac;
		quality = _cmbFlac.text(); // text is quality setting itself
	}

	const size_t maxThreads = _cmbNumThreads.text().to_sizet();
	const size_t numFiles = files.size();

	DlgRun::Opts opts{
		.lamePath = *pLamePath,
		.flacPath = *pFlacPath,
		.files = lib::move(files),
		.destFolder = destFolder.is_empty()
			? lib::make_none<Str>()
			: lib::make_opt<Str>(lib::move(destFolder)),
		.target = target,
		.delSrc = delSrc,
		.isVbr = isVbr,
		.quality = lib::move(quality),
		.numThreads = lib::min(maxThreads, numFiles),
	};
	return lib::make_opt<DlgRun::Opts>(lib::move(opts));
}
