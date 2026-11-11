#include "ui_aux.hpp"
#include "com.hpp"
#include "file.hpp"
#include <shellapi.h>
#include <ShObjIdl.h>
using namespace lib;
using namespace ui;

[[nodiscard]] static Pair<int, int> log_pixels() {
	static int logPixelsX = 0, logPixelsY = 0;
	if (!logPixelsX) {
		const HDC hdcScreen = GetDC(nullptr);
		logPixelsX = GetDeviceCaps(hdcScreen, LOGPIXELSX);
		logPixelsY = GetDeviceCaps(hdcScreen, LOGPIXELSY);
		ReleaseDC(nullptr, hdcScreen);
	}
	return {logPixelsX, logPixelsY};
}

int ui::dpi_x(int xVal) {
	auto [logPixelsX, logPixelsY] = log_pixels();
	return MulDiv(xVal, logPixelsX, 96);
}

int ui::dpi_y(int yVal) {
	auto [logPixelsX, logPixelsY] = log_pixels();
	return MulDiv(yVal, logPixelsY, 96);
}


static bool taskdlg_base(const BaseDialog *pOwner, PCWSTR icon, bool isAsk,
	StrVw title, StrVw top, StrVw body, StrVw okBtn)
{
	const TASKDIALOG_BUTTON customBtns[] = {
		{.nButtonID = IDOK,     .pszButtonText = okBtn.is_empty() ? L"&OK" : okBtn.ptr()},
		{.nButtonID = IDCANCEL, .pszButtonText = L"&Cancel"},
	};
	const UINT nBtns = isAsk ? 2 : 1;

	const TASKDIALOGCONFIG tdc{
		.cbSize = sizeof(TASKDIALOGCONFIG),
		.hwndParent = pOwner ? pOwner->hwnd() : nullptr,
		.hInstance = HIWORD(icon) ? nullptr : GetModuleHandleW(nullptr), // TD_*_ICON constants will have HIWORD set
		.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW,
		.pszWindowTitle = title.ptr(),
		.pszMainIcon = icon,
		.pszMainInstruction = top.ptr(),
		.pszContent = body.ptr(),
		.cButtons = nBtns,
		.pButtons = customBtns,
	};

	int pnButton = 0;
	TaskDialogIndirect(&tdc, &pnButton, nullptr, nullptr);
	return pnButton == IDOK;
}

void ui::msg_ok(const BaseDialog *pOwner, StrVw title, StrVw body) {
	taskdlg_base(pOwner, TD_INFORMATION_ICON, false, title, nullptr, body, nullptr);
}

void ui::msg_warn(const BaseDialog *pOwner, StrVw title, StrVw body) {
	taskdlg_base(pOwner, TD_WARNING_ICON, false, title, nullptr, body, nullptr);
}

void ui::msg_err(const BaseDialog *pOwner, StrVw title, StrVw body) {
	taskdlg_base(pOwner, TD_ERROR_ICON, false, title, nullptr, body, nullptr);
}

bool ui::msg_ask(const BaseDialog *pOwner, StrVw title, StrVw body, StrVw okBtn) {
	return taskdlg_base(pOwner, TD_WARNING_ICON, true, title, nullptr, body, okBtn);
}

void ui::msg_about(const BaseDialog *pOwner, WORD iconId) {
	VersionInfo ver{};
	ver.load();

	Str title = str::fmt(L"%s v%u.%u.%u",
		ver.fileDescription, ver.version[0], ver.version[1], ver.version[2]);

	const Str cdate = str::to_wide(__DATE__), ctime = str::to_wide(__TIME__);
	const Str msg = str::fmt(
		L"%s\n"
		L"Written in C++20\n"
		L"%s"
		L"Built %s %s",
		ver.legalCopyright,
	#ifdef _MSC_VER
		str::fmt(L"Compiled with MSVC v%u.%u\n", _MSC_VER / 100, _MSC_VER % 100),
	#else
		L"",
	#endif
		cdate, ctime);

	taskdlg_base(pOwner, iconId ? MAKEINTRESOURCEW(iconId) : TD_INFORMATION_ICON,
		false, L"About", title, msg, nullptr);
}


[[nodiscard]] static Vec<COMDLG_FILTERSPEC> build_filter_spec(StrVw pipedFilterSpec, Vec<Str> &cfsBuf) {
	cfsBuf = pipedFilterSpec.split(L"|");
	Vec<COMDLG_FILTERSPEC> cfs{};
	cfs.reserve(cfsBuf.size() / 2);
	for (size_t i = 0; i < cfsBuf.size(); i += 2) {
		cfsBuf[i].trim_spaces();
		cfsBuf[i + 1].trim_spaces();
		cfs.append({.pszName = cfsBuf[i].ptr(), .pszSpec = cfsBuf[i + 1].ptr()});
	}
	return cfs;
}

Str ui::file_open(const BaseDialog *pOwner, StrVw pipedFilterSpec) {
	ComPtr<IFileOpenDialog> fod{};
	fod.co_create_instance(CLSID_FileOpenDialog);

	FILEOPENDIALOGOPTIONS defOpts = 0;
	fod->GetOptions(&defOpts);
	fod->SetOptions(defOpts | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);

	Vec<Str> cfsBuf{};
	Vec<COMDLG_FILTERSPEC> cfs = build_filter_spec(pipedFilterSpec, cfsBuf);
	fod->SetFileTypes(static_cast<UINT>(cfs.size()), cfs.ptr());
	fod->SetFileTypeIndex(1); // one-based

	if (fod->Show(pOwner->hwnd()) == HRESULT_FROM_WIN32(ERROR_CANCELLED))
		return {}; // user cancelled

	ComPtr<IShellItem> item{};
	fod->GetResult(item.pptr());

	CoStr filenameBuf{};
	item->GetDisplayName(SIGDN_FILESYSPATH, filenameBuf.pptr());
	return Str{filenameBuf};
}

Vec<Str> ui::file_open_multi(const BaseDialog *pOwner, StrVw pipedFilterSpec) {
	ComPtr<IFileOpenDialog> fod{};
	fod.co_create_instance(CLSID_FileOpenDialog);

	FILEOPENDIALOGOPTIONS defOpts = 0;
	fod->GetOptions(&defOpts);
	fod->SetOptions(defOpts | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_ALLOWMULTISELECT);

	Vec<Str> cfsBuf{};
	Vec<COMDLG_FILTERSPEC> cfs = build_filter_spec(pipedFilterSpec, cfsBuf);
	fod->SetFileTypes(static_cast<UINT>(cfs.size()), cfs.ptr());
	fod->SetFileTypeIndex(1); // one-based

	if (fod->Show(pOwner->hwnd()) == HRESULT_FROM_WIN32(ERROR_CANCELLED))
		return {}; // user cancelled

	ComPtr<IShellItemArray> arr{};
	fod->GetResults(arr.pptr());

	DWORD count = 0;
	arr->GetCount(&count);

	Vec<Str> filenames{}; // to be returned
	filenames.reserve(count);

	for (DWORD i = 0; i < count; ++i) {
		ComPtr<IShellItem> item{};
		arr->GetItemAt(i, item.pptr());

		CoStr filenameBuf{};
		item->GetDisplayName(SIGDN_FILESYSPATH, filenameBuf.pptr());
		filenames.append(filenameBuf);
	}
	return filenames;
}

Str ui::file_save(const BaseDialog *pOwner, StrVw pipedFilterSpec) {
	ComPtr<IFileSaveDialog> fsd{};
	fsd.co_create_instance(CLSID_FileSaveDialog);

	FILEOPENDIALOGOPTIONS defOpts = 0;
	fsd->GetOptions(&defOpts);
	fsd->SetOptions(defOpts | FOS_FORCEFILESYSTEM | FOS_STRICTFILETYPES);

	Vec<Str> cfsBuf{};
	Vec<COMDLG_FILTERSPEC> cfs = build_filter_spec(pipedFilterSpec, cfsBuf);
	fsd->SetFileTypes(static_cast<UINT>(cfs.size()), cfs.ptr());
	fsd->SetFileTypeIndex(1); // one-based

	if (!cfsBuf.is_empty()) [[likely]] {
		Str defExt = cfsBuf[1].substr(2); // 1st extension; remove "*.", leave just the letters
		fsd->SetDefaultExtension(defExt.ptr()); // so that chosen extension is automatically appended to file name
	}

	if (fsd->Show(pOwner->hwnd()) == HRESULT_FROM_WIN32(ERROR_CANCELLED))
		return {}; // user cancelled

	ComPtr<IShellItem> item{};
	fsd->GetResult(item.pptr());

	CoStr filenameBuf{};
	item->GetDisplayName(SIGDN_FILESYSPATH, filenameBuf.pptr());
	return Str{filenameBuf};
}

Str ui::folder_open(const BaseDialog *pOwner, StrVw defFolder) {
	ComPtr<IFileOpenDialog> fod{};
	fod.co_create_instance(CLSID_FileOpenDialog);

	FILEOPENDIALOGOPTIONS defOpts = 0;
	fod->GetOptions(&defOpts);
	fod->SetOptions(defOpts | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_PICKFOLDERS);

	ComPtr<IShellItem> ishDefFolder{};
	if (!defFolder.is_empty() && file::is_dir(defFolder)) {
		SHCreateItemFromParsingName(defFolder.ptr(), nullptr, IID_IShellItem, ishDefFolder.pptr<void>());
		fod->SetFolder(ishDefFolder.ptr());
	}

	if (fod->Show(pOwner->hwnd()) == HRESULT_FROM_WIN32(ERROR_CANCELLED))
		return {}; // user cancelled

	ComPtr<IShellItem> item{};
	fod->GetResult(item.pptr());

	CoStr filenameBuf{};
	item->GetDisplayName(SIGDN_FILESYSPATH, filenameBuf.pptr());
	return Str{filenameBuf};
}


Layout::Layout(const BaseDialog *pParent, size_t numCtrlsReserve)
	: _pParent{pParent}, _children{}, _szOrig{}
{
	if (numCtrlsReserve)
		_children.reserve(numCtrlsReserve);
}

void Layout::rearrange(WORD req, SIZE sz) const {
	if (_children.is_empty() || req == SIZE_MINIMIZED)
		return; // no need to resize if window is minimized

	const HDWP hdwp = BeginDeferWindowPos(static_cast<int>(_children.size()));

	for (auto &&c : _children) {
		WORD flags = SWP_NOZORDER;

		switch (c.lay) {
		case Lay::move_move: // repos both horz and vert
			flags |= SWP_NOSIZE;
			break;
		case Lay::resz_resz: // resize both horz and vert
			flags |= SWP_NOMOVE;
		}

		DeferWindowPos(hdwp, c.hCtrl, nullptr,
			(c.lay == Lay::move_hold || c.lay == Lay::move_move || c.lay == Lay::move_resz) // horz move
				? sz.cx - _szOrig.cx + c.rcOrig.left
				: c.rcOrig.left, // keep original horz pos
			(c.lay == Lay::hold_move || c.lay == Lay::move_move || c.lay == Lay::resz_move) // vert move
				? sz.cy - _szOrig.cy + c.rcOrig.top
				: c.rcOrig.top, // keep original vert pos
			(c.lay == Lay::resz_hold || c.lay == Lay::resz_move || c.lay == Lay::resz_resz) // horz resize
				? sz.cx - _szOrig.cx + c.rcOrig.right - c.rcOrig.left
				: c.rcOrig.right - c.rcOrig.left, // keep original width
			(c.lay == Lay::hold_resz || c.lay == Lay::move_resz || c.lay == Lay::resz_resz) // vert resize
				? sz.cy - _szOrig.cy + c.rcOrig.bottom - c.rcOrig.top
				: c.rcOrig.bottom - c.rcOrig.top, // keep original height
			flags);
	}

	EndDeferWindowPos(hdwp);
}

Layout& Layout::add(WORD ctrlId, Lay layoutBehavior) {
	if (_children.is_empty()) { // first control being added?
		RECT rcParent{};
		GetClientRect(_pParent->hwnd(), &rcParent);
		_szOrig.cx = rcParent.right; // save original parent client area
		_szOrig.cy = rcParent.bottom;
	}

	const HWND hCtrl = GetDlgItem(_pParent->hwnd(), ctrlId);
	RECT rcOrig{};
	GetWindowRect(hCtrl, &rcOrig); // relative to screen
	ScreenToClient(_pParent->hwnd(), reinterpret_cast<POINT*>(&rcOrig)); // now relative to parent
	ScreenToClient(_pParent->hwnd(), reinterpret_cast<POINT*>(&rcOrig.right));
	_children.append({hCtrl, layoutBehavior, rcOrig});
	return *this;
}


ImageList& ImageList::destroy() {
	if (_hIL) {
		ImageList_Destroy(_hIL);
		_hIL = nullptr;
	}
	return *this;
}

ImageList& ImageList::_raw_create(int resolution) {
	destroy();
	_hIL = ImageList_Create(resolution, resolution, ILC_COLOR32, 1, 4); // arbitrary grow size
	_resolution = resolution;
	return *this;
}

void ImageList::_raw_add_file_ext(StrVw fileExt) const {
	SHFILEINFOW shfi{};
	const Str extBuf = L"*." + fileExt;
	SHGetFileInfoW(extBuf.ptr(), FILE_ATTRIBUTE_NORMAL, &shfi, sizeof(shfi),
		SHGFI_USEFILEATTRIBUTES | SHGFI_ICON | (_resolution == 16 ? SHGFI_SMALLICON : SHGFI_LARGEICON));
	ImageList_AddIcon(_hIL, shfi.hIcon);
	DestroyIcon(shfi.hIcon);
}

void ImageList::_raw_add_resource(WORD iconId) const {
	const HICON hIcon = LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(iconId));
	ImageList_AddIcon(_hIL, hIcon);
}


HRESULT STDMETHODCALLTYPE DropTarget::Impl::QueryInterface(REFIID riid, void **ppvObject) {
	if (riid == IID_IDropTarget || riid == IID_IUnknown) {
		AddRef();
		*ppvObject = this;
		return S_OK;
	}
	*ppvObject = nullptr;
	return E_NOINTERFACE;
}

ULONG STDMETHODCALLTYPE DropTarget::Impl::AddRef() {
	return static_cast<ULONG>(++refCount);
}

ULONG STDMETHODCALLTYPE DropTarget::Impl::Release() {
	const ULONG c = static_cast<ULONG>(--refCount);
	if (!c)
		Ptr<Impl> p{this}; // free pointer
	return c;
}

[[nodiscard]] static Res<Vec<Str>> get_drop_files(IDataObject *pDataObj) {
	FORMATETC fetc{
		.cfFormat = CF_HDROP,
		.ptd = nullptr,
		.dwAspect = DVASPECT_CONTENT,
		.lindex = -1,
		.tymed = TYMED_HGLOBAL,
	};
	STGMEDIUM medium{};

	if (HRESULT hr = pDataObj->GetData(&fetc, &medium); FAILED(hr)) [[unlikely]] {
		return make_err<Vec<Str>>(L"IDataObject::GetData failed.\n" + str::fmt_err(hr, true));
	}

	const HGLOBAL hFiles = medium.hGlobal;
	const HDROP hDrop = reinterpret_cast<HDROP>(GlobalLock(hFiles));

	const UINT count = DragQueryFileW(hDrop, 0xffff'ffff, nullptr, 0);
	Vec<Str> paths{};
	paths.reserve(count);
	WCHAR buf[MAX_PATH]{};
	for (UINT i = 0; i < count; ++i) {
		DragQueryFileW(hDrop, i, buf, ARRAYSIZE(buf));
		paths.append(buf);
	}

	//DragFinish(hDrop); // will crash ReleaseStgMedium()
	GlobalUnlock(hFiles);
	ReleaseStgMedium(&medium);
	return make_ok<Vec<Str>>(move(paths));
}

HRESULT STDMETHODCALLTYPE DropTarget::Impl::DragEnter(IDataObject *pDataObj,
	[[maybe_unused]] DWORD grfKeyState, [[maybe_unused]] POINTL pt, DWORD *pdwEffect)
{
	proceedDrop = false; // restore default
	filesCache.clear();

	HWND hParent = GetAncestor(hWndTarget, GA_ROOT);

	Res<Vec<Str>> resFiles = get_drop_files(pDataObj);
	if (!resFiles) [[unlikely]] {
		MessageBoxW(hParent, resFiles.err_ref().ptr(),
			L"IDropTarget::DragEnter failed", MB_ICONERROR);
		return S_OK;
	}
	filesCache = resFiles.ok_move();

	LRESULT bRet = SendMessageW(hParent,
		_lib_internal::WM_DROPTARGET_ENTER, _lib_internal::WM_DROPTARGET_ENTER,
		reinterpret_cast<LPARAM>(&filesCache));
	proceedDrop = bRet;
	*pdwEffect = bRet ? DROPEFFECT_COPY : DROPEFFECT_NONE;
	return S_OK;
}

HRESULT STDMETHODCALLTYPE DropTarget::Impl::DragOver(
	[[maybe_unused]] DWORD grfKeyState, [[maybe_unused]] POINTL pt, DWORD *pdwEffect)
{
	*pdwEffect = proceedDrop ? DROPEFFECT_COPY : DROPEFFECT_NONE; // preserve from DragEnter
	return S_OK;
}

HRESULT STDMETHODCALLTYPE DropTarget::Impl::Drop([[maybe_unused]] IDataObject *pDataObj,
	[[maybe_unused]] DWORD grfKeyState, [[maybe_unused]] POINTL pt, DWORD *pdwEffect)
{
	if (proceedDrop) {
		SendMessageW(GetAncestor(hWndTarget, GA_ROOT),
			_lib_internal::WM_DROPTARGET_DROP, _lib_internal::WM_DROPTARGET_DROP,
			reinterpret_cast<LPARAM>(&filesCache));
	}

	proceedDrop = false; // restore default
	filesCache.clear();

	*pdwEffect = DROPEFFECT_COPY;
	return S_OK;
}

Res<void> DropTarget::revoke_drag_drop() {
	if (!_pImpl.ptr())
		return make_ok<void>();

	if (HRESULT hr = RevokeDragDrop(_pImpl->hWndTarget); FAILED(hr)) [[unlikely]] {
		return make_err<void>(L"RevokeDragDrop failed.\n" + str::fmt_err(hr, true));
	}
	return make_ok<void>();
}

Res<void> DropTarget::_raw_register(HWND hWnd) {
	if (_pImpl.ptr()) [[unlikely]] {
		return make_err<void>(L"Cannot register a DropTarget twice.");
	}

	_pImpl = ComPtr<Impl>{make_ptr<Impl>().leak()};
	if (HRESULT hr = RegisterDragDrop(hWnd, _pImpl.ptr()); FAILED(hr)) [[unlikely]] { // calls AddRef()
		return make_err<void>(L"RegisterDragDrop failed.\n" + str::fmt_err(hr, true));
	}

	_pImpl->hWndTarget = hWnd;
	return make_ok<void>();
}


const Menu& Menu::add(StrVw text, WORD cmdId) const {
	AppendMenuW(_hMenu, MF_STRING, cmdId, text.ptr());
	return *this;
}

const Menu& Menu::add_sep() const {
	AppendMenuW(_hMenu, MF_SEPARATOR, 0, nullptr);
	return *this;
}

MenuSub Menu::add_sub(StrVw text) const {
	HMENU hMenuNew = CreatePopupMenu();
	AppendMenuW(_hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hMenuNew), text.ptr()); // now owned by parent menu
	return MenuSub{_hMenu, hMenuNew, nullptr}; // non-owning
}

const Menu& Menu::enable_cmd(bool doEnable, WORD cmdId) const {
	EnableMenuItem(_hMenu, cmdId, MF_BYCOMMAND | (doEnable ? MF_ENABLED : MF_GRAYED));
	return *this;
}

const Menu& Menu::set_default_cmd(WORD cmdId) const {
	SetMenuDefaultItem(_hMenu, cmdId, FALSE);
	return *this;
}

const Menu& Menu::set_cmd_text(WORD cmdId, StrVw text) const {
	const MENUITEMINFOW mii{
		.cbSize = sizeof(MENUITEMINFOW),
		.fMask = MIIM_STRING,
		.dwTypeData = const_cast<LPWSTR>(text.ptr()),
	};
	SetMenuItemInfoW(_hMenu, cmdId, FALSE, &mii);
	return *this;
}

const Menu& Menu::show_at_point(POINT pos, HWND hOwner, HWND hChildCoordsRelativeTo) const {
	ClientToScreen(hChildCoordsRelativeTo, &pos);
	SetForegroundWindow(hOwner);
	TrackPopupMenu(_hMenu, TPM_LEFTBUTTON, pos.x, pos.y, 0, hOwner, nullptr);
	PostMessageW(hOwner, WM_NULL, 0, 0); // necessary according to TrackPopupMenu docs
	return *this;
}


MenuResource& MenuResource::operator=(MenuResource &&other) {
	destroy();
	swap(_hMenu, other._hMenu);
	return *this;
}

MenuResource& MenuResource::destroy() {
	if (_hMenu) {
		DestroyMenu(_hMenu);
		_hMenu = nullptr;
	}
	return *this;
}

MenuResource& MenuResource::create_popup() {
	destroy();
	_hMenu = CreatePopupMenu();
	return *this;
}

MenuResource& MenuResource::create_toplevel() {
	destroy();
	_hMenu = CreateMenu();
	return *this;
}

HMENU MenuResource::leak() {
	HMENU h = _hMenu;
	_hMenu = nullptr;
	return h;
}

MenuResource& MenuResource::load_from_resource(HINSTANCE hInst, WORD menuId) {
	destroy();
	_hMenu = LoadMenuW(hInst, MAKEINTRESOURCEW(menuId));
	return *this;
}

MenuResource& MenuResource::load_from_resource(HWND hParent, WORD menuId) {
	return load_from_resource(reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hParent, GWLP_HINSTANCE)), menuId);
}


const MenuSub& MenuSub::add(StrVw text, WORD cmdId) const {
	_current().add(text, cmdId);
	return *this;
}

const MenuSub& MenuSub::add_sep() const {
	_current().add_sep();
	return *this;
}

MenuSub MenuSub::add_sub(StrVw text) const {
#ifdef _DEBUG
	if (_hMenu2) [[unlikely]] {
		MessageBoxW(nullptr,
			L"MenuSub must be at max 3 levels deep. If you need more, create it manually.",
			L"Menu error", MB_ICONERROR);
		return MenuSub{nullptr, nullptr, nullptr};
	}
#endif

	HMENU hMenuNew = CreatePopupMenu();
	AppendMenuW(_current().hmenu(), MF_POPUP, reinterpret_cast<UINT_PTR>(hMenuNew), text.ptr()); // now owned by parent menu

	return _hMenu1 ? MenuSub{_hMenu0, _hMenu1, hMenuNew} : MenuSub{_hMenu0, hMenuNew, nullptr};
}

Menu MenuSub::_current() const {
	if (_hMenu2)      return Menu{_hMenu2};
	else if (_hMenu1) return Menu{_hMenu1};
	else              return Menu{_hMenu0};
}
