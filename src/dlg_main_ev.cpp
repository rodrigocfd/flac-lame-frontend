#include <crtdbg.h>
#include "dlg_main.hpp"
using std::vector;
using std::wstring;
namespace path = wd::path;
namespace str = wd::str;
namespace ui = wd::ui;

int APIENTRY wWinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE, _In_ LPWSTR, _In_ int cmdShow) {
	int ret = 0;
	{
		wd::OleInit ole{};
		DlgMain dlg{};
		ui::run_main_dialog(hInst, cmdShow, dlg, {
			{ui::Acc::Key::ctrl, 'O', id::MNU_OPENFILES},
			{ui::Acc::Key::none, VK_F1, id::MNU_ABOUT},
		});
	}
	if (_CrtDumpMemoryLeaks())
		MessageBoxW(nullptr, L"A memory leak was found.", L"Memory leak", MB_ICONERROR);
	return ret;
}

bool DlgMain::on_init_dialog() {
	RECT rc{};
	GetWindowRect(hwnd(), &rc); // in screen coords
	_szWndOrig.x = rc.right - rc.left; // for MINMAXINFO
	_szWndOrig.y = rc.bottom - rc.top;

	_mnuFiles.create_popup()
		.add(L"&Open files...\tCtrl+O", id::MNU_OPENFILES)
		.add(L"&Remove selected\tDel", id::MNU_REMSELECTED)
		.add_sep()
		.add(L"&About...\tF1", id::MNU_ABOUT);
	_imgList.create16().add_file_ext({L"mp3", L"flac", L"wav"});
	_lstFiles.activate_mods(_mnuFiles)
		.set_full_row_sel()
		.set_image_list16(_imgList)
		.col_add(L"File", 1)
		.col_add(L"Size", ui::dpi_x(70))
		.item_sort({ {_lstFilesSort.col, _lstFilesSort.asc} })
		.col(0).set_width_to_fill();
	_lstFiles.col(1).set_align(ui::ListView::Align::center);
	(void)_dropTarget.register_drag_drop(_lstFiles); // revoked in WM_DESTROY

	_cmbCbr.add({
		L"32 kbps", L"40 kbps", L"48 kbps", L"56 kbps",
		L"64 kbps", L"80 kbps", L"96 kbps", L"112 kbps",
		L"128 kbps; default",
		L"160 kbps", L"192 kbps", L"224 kbps", L"256 kbps", L"320 kbps"
	});
	_cmbVbr.add({
		L"0 (~245 kbps)", L"1 (~225 kbps)", L"2 (~190 kbps)", L"3 (~175 kbps)",
		L"4 (~165 kbps); default",
		L"5 (~130 kbps)", L"6 (~115 kbps)", L"7 (~100 kbps)", L"8 (~85 kbps)", L"9 (~65 kbps)"
	});
	_cmbFlac.add({L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8"});
	set_initial_number_of_threads();

	_layout.add(ui::Lay::resz_resz, id::LST_FILES)
		.add(ui::Lay::hold_move, id::LBL_DEST)
		.add(ui::Lay::resz_move, id::TXT_DEST)
		.add(ui::Lay::move_move, id::BTN_DEST)
		.add(ui::Lay::hold_move, {
			id::FRA_CONV, id::RAD_MP3, id::RAD_FLAC, id::RAD_WAV,
			id::RAD_CBR, id::RAD_VBR, id::CMB_CBR, id::CMB_VBR, id::LBL_LEVEL, id::CMB_FLAC,
			id::CHK_DELSRC, id::LBL_NUMTHREADS, id::CMB_NUMTHREADS,
		})
		.add(ui::Lay::move_move, id::BTN_RUN);

	if (!update_ui_with_ini()) [[unlikely]] {
		PostMessageW(hwnd(), WM_CLOSE, 0, 0);
	}
	return true;
}

void DlgMain::on_destroy() {
	save_ui_to_ini();
	(void)_dropTarget.revoke_drag_drop(); // registered in WM_INITDIALOG
	PostQuitMessage(0);
}

bool DlgMain::on_get_min_max_info(MINMAXINFO &mmi) {
	mmi.ptMinTrackSize = _szWndOrig;
	return true;
}

void DlgMain::on_size(WORD req, SIZE sz) {
	if (req != SIZE_MINIMIZED) [[likely]] {
		_layout.rearrange(req, sz);
		_lstFiles.col(0).set_width_to_fill();
	}
}

void DlgMain::on_init_menu_popup(HMENU hMenu) {
	if (_mnuFiles.hmenu() == hMenu) [[likely]] {
		_mnuFiles.enable_cmd(_lstFiles.item_selected_count() > 0, id::MNU_REMSELECTED);
	}
}

bool DlgMain::on_drag_enter(const vector<wstring> &files) {
	for (auto &&f : files) {
		if (str::ends_with_i(f, {L".mp3", L".wav", L".flac"}))
			return true;
	}
	return false;
}

void DlgMain::on_drag_drop(const vector<wstring> &files) {
	for (auto &&file : files) {
		if (path::is_dir(file)) {
			for (auto &&subFile : wd::DirIter{file}) { // go only 1 level deep
				if (str::ends_with_i(subFile.path, {L".mp3", L".flac", L".wav"}))
					add_file_to_list(subFile.path);
			}
		} else {
			if (str::ends_with_i(file, {L".mp3", L".flac", L".wav"}))
				add_file_to_list(file);
		}
	}
	update_file_count();
	sort_list_files();
}

bool DlgMain::on_command(WORD cmdId, [[maybe_unused]] WORD code) {
	switch (cmdId) {
		case id::MNU_OPENFILES:   menu_open_files(); return true;
		case id::MNU_REMSELECTED: menu_rem_selected(); return true;
		case id::MNU_ABOUT:       ui::msg_about(this, id::ICO_BURGUNDY); return true;
		case id::BTN_DEST:        btn_dest(); return true;
		case id::RAD_MP3:
		case id::RAD_FLAC:
		case id::RAD_WAV:
		case id::RAD_CBR:
		case id::RAD_VBR:         rad_click(); return true;
		case id::BTN_RUN:         btn_run(); return true;
	}
	return false;
}

bool DlgMain::on_notify(NMHDR &nm) {
	switch (nm.idFrom) {
		case id::LST_FILES:
			switch (nm.code) {
				case LVN_KEYDOWN:
					switch (reinterpret_cast<const NMLVKEYDOWN&>(nm).wVKey) {
						case VK_DELETE: menu_rem_selected(); return true;
					}
					break;
				case LVN_DELETEITEM: lst_delete_item(reinterpret_cast<const NMLISTVIEW&>(nm)); return true;
				case HDN_ITEMCLICK:  lst_header_click(reinterpret_cast<const NMHEADERW&>(nm)); return true;
			}
			break;
	}
	return false;
}
