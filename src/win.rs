#[cfg(target_os = "windows")]
mod imp {
    pub type Hwnd = isize;

    #[repr(C)]
    struct Point {
        x: i32,
        y: i32,
    }

    #[repr(C)]
    struct Rect {
        left: i32,
        top: i32,
        right: i32,
        bottom: i32,
    }

    struct EnumCtx {
        pid: u32,
        best: Hwnd,
        area: i64,
    }

    const SM_SWAPBUTTON: i32 = 23;
    const VK_LBUTTON: i32 = 0x01;
    const VK_RBUTTON: i32 = 0x02;

    #[link(name = "user32")]
    extern "system" {
        fn GetCursorPos(point: *mut Point) -> i32;
        fn ScreenToClient(hwnd: Hwnd, point: *mut Point) -> i32;
        fn GetDpiForWindow(hwnd: Hwnd) -> u32;
        fn GetAsyncKeyState(vk: i32) -> i16;
        fn GetSystemMetrics(index: i32) -> i32;
        fn EnumWindows(callback: extern "system" fn(Hwnd, isize) -> i32, lparam: isize) -> i32;
        fn GetWindowThreadProcessId(hwnd: Hwnd, pid: *mut u32) -> u32;
        fn IsWindowVisible(hwnd: Hwnd) -> i32;
        fn GetWindowRect(hwnd: Hwnd, rect: *mut Rect) -> i32;
    fn GetClientRect(hwnd: Hwnd, rect: *mut Rect) -> i32;
    }

    #[link(name = "kernel32")]
    extern "system" {
        fn GetCurrentProcessId() -> u32;
    }

    extern "system" fn enum_window(hwnd: Hwnd, lparam: isize) -> i32 {
        unsafe {
            let ctx = &mut *(lparam as *mut EnumCtx);
            let mut pid = 0u32;
            GetWindowThreadProcessId(hwnd, &mut pid);
            if pid == ctx.pid && IsWindowVisible(hwnd) != 0 {
                let mut rect = Rect {
                    left: 0,
                    top: 0,
                    right: 0,
                    bottom: 0,
                };
                if GetWindowRect(hwnd, &mut rect) != 0 {
                    let area = (rect.right - rect.left) as i64 * (rect.bottom - rect.top) as i64;
                    if area > ctx.area {
                        ctx.area = area;
                        ctx.best = hwnd;
                    }
                }
            }
            1
        }
    }

    pub fn find_main_window() -> Option<Hwnd> {
        let mut ctx = EnumCtx {
            pid: unsafe { GetCurrentProcessId() },
            best: 0,
            area: 0,
        };
        unsafe { EnumWindows(enum_window, &mut ctx as *mut EnumCtx as isize) };
        (ctx.best != 0).then_some(ctx.best)
    }

    pub fn cursor_client_logical(hwnd: Hwnd, logical_width: f32) -> Option<(f32, f32)> {
        let mut point = Point { x: 0, y: 0 };
        unsafe {
            if GetCursorPos(&mut point) == 0 || ScreenToClient(hwnd, &mut point) == 0 {
                return None;
            }
            let scale = client_scale(hwnd, logical_width);
            Some((point.x as f32 / scale, point.y as f32 / scale))
        }
    }

    fn client_scale(hwnd: Hwnd, logical_width: f32) -> f32 {
        if logical_width > 1.0 {
            let mut rect = Rect {
                left: 0,
                top: 0,
                right: 0,
                bottom: 0,
            };
            if unsafe { GetClientRect(hwnd, &mut rect) } != 0 && rect.right > 0 {
                return rect.right as f32 / logical_width;
            }
        }
        dpi_scale(hwnd)
    }

    pub fn primary_mouse_down() -> bool {
        unsafe {
            let swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
            let key = if swapped { VK_RBUTTON } else { VK_LBUTTON };
            (GetAsyncKeyState(key) as u16 & 0x8000) != 0
        }
    }

    fn dpi_scale(hwnd: Hwnd) -> f32 {
        unsafe {
            let dpi = GetDpiForWindow(hwnd);
            if dpi == 0 {
                1.0
            } else {
                dpi as f32 / 96.0
            }
        }
    }

}

#[cfg(not(target_os = "windows"))]
mod imp {
    pub type Hwnd = isize;

    pub fn find_main_window() -> Option<Hwnd> {
        None
    }

    pub fn cursor_client_logical(_hwnd: Hwnd, _logical_width: f32) -> Option<(f32, f32)> {
        None
    }

    pub fn primary_mouse_down() -> bool {
        false
    }
}

pub use imp::*;
