const std = @import("std");

const base_cpp_flags: []const []const u8 = &.{
    "-std=c++14",
    "-DTVISION_NO_STL",
    "-Wall",
    "-Wextra",
    "-Wno-deprecated",
    "-Wno-unknown-pragmas",
    "-Wno-pragmas",
    "-Wno-missing-field-initializers",
};

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});
    const upstream = b.dependency("tvision", .{});

    if (comptime @hasDecl(std.Build, "addStaticLibrary")) {
        build_014(b, target, optimize, upstream);
    } else {
        build_015(b, target, optimize, upstream);
    }
}

fn resolvedTarget(target: anytype) std.Target {
    if (@TypeOf(target) == std.Build.ResolvedTarget) {
        return target.result;
    }
    return target.query.result;
}

fn cppFlags(target: anytype) []const []const u8 {
    const t = resolvedTarget(target);
    const is_windows = t.os.tag == .windows;
    const is_linux = t.os.tag == .linux;

    if (is_windows) {
        return base_cpp_flags ++ &[_][]const u8{
            "-D_CRT_NONSTDC_NO_WARNINGS",
            "-D_CRT_SECURE_NO_WARNINGS",
            "-D_WIN32_WINNT=0x0600",
        };
    } else if (is_linux) {
        return base_cpp_flags ++ &[_][]const u8{
            "-DHAVE_NCURSES",
            "-D_GNU_SOURCE",
        };
    } else {
        // macOS and others: ncurses available, no _GNU_SOURCE
        return base_cpp_flags ++ &[_][]const u8{
            "-DHAVE_NCURSES",
        };
    }
}

fn addPlatformIncludePaths(lib: anytype, target: anytype, upstream: anytype) void {
    const t = resolvedTarget(target);
    if (t.os.tag == .linux) {
        lib.addSystemIncludePath(.{ .cwd_relative = "/usr/include/ncursesw" });
        lib.addSystemIncludePath(.{ .cwd_relative = "/usr/include" });
    } else if (t.os.tag == .macos) {
        // macOS has no malloc.h - use tvision's compat shim
        lib.addIncludePath(upstream.path("include/tvision/compat/malloc"));
    }
}

// Zig 0.14.x
fn build_014(b: *std.Build, target: anytype, optimize: anytype, upstream: anytype) void {
    const lib = b.addStaticLibrary(.{
        .name = "tvision",
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });

    lib.linkLibCpp();
    lib.installHeadersDirectory(upstream.path("include/tvision"), "tvision", .{});

    lib.addIncludePath(upstream.path("include"));
    lib.addIncludePath(upstream.path("include/tvision"));
    lib.addIncludePath(upstream.path("include/tvision/compat/borland"));
    lib.addIncludePath(upstream.path("include/tvision/compat/windows"));
    addPlatformIncludePaths(lib, target, upstream);

    lib.addCSourceFiles(.{
        .root = upstream.path(""),
        .files = tvision_sources,
        .flags = cppFlags(target),
    });

    b.installArtifact(lib);
}

// Zig 0.15+
fn build_015(b: *std.Build, target: anytype, optimize: anytype, upstream: anytype) void {
    const mod = b.addModule("tvision_mod", .{
        .target = target,
        .optimize = optimize,
    });

    mod.link_libc = true;
    mod.linkSystemLibrary("c++", .{});

    mod.addIncludePath(upstream.path("include"));
    mod.addIncludePath(upstream.path("include/tvision"));
    mod.addIncludePath(upstream.path("include/tvision/compat/borland"));
    mod.addIncludePath(upstream.path("include/tvision/compat/windows"));
    addPlatformIncludePaths(mod, target, upstream);

    mod.addCSourceFiles(.{
        .root = upstream.path(""),
        .files = tvision_sources,
        .flags = cppFlags(target),
    });

    const lib = b.addLibrary(.{
        .name = "tvision",
        .root_module = mod,
        .linkage = .static,
    });

    lib.installHeadersDirectory(upstream.path("include/tvision"), "tvision", .{});

    b.installArtifact(lib);
}

const tvision_sources: []const []const u8 = &.{
    "source/platform/ansiwrit.cpp",
    "source/platform/base64.cpp",
    "source/platform/codepage.cpp",
    "source/platform/colors.cpp",
    "source/platform/conctl.cpp",
    "source/platform/dir.cpp",
    "source/platform/dispbuff.cpp",
    "source/platform/errredir.cpp",
    "source/platform/events.cpp",
    "source/platform/far2l.cpp",
    "source/platform/findfrst.cpp",
    "source/platform/gpminput.cpp",
    "source/platform/hardware.cpp",
    "source/platform/linuxcon.cpp",
    "source/platform/mutex.cpp",
    "source/platform/ncurdisp.cpp",
    "source/platform/ncursinp.cpp",
    "source/platform/platfchr.cpp",
    "source/platform/platform.cpp",
    "source/platform/sighandl.cpp",
    "source/platform/sigwinch.cpp",
    "source/platform/strings.cpp",
    "source/platform/termio.cpp",
    "source/platform/ttext.cpp",
    "source/platform/unixclip.cpp",
    "source/platform/unixcon.cpp",
    "source/platform/utf8.cpp",
    "source/platform/win32con.cpp",
    "source/platform/winwidth.cpp",
    "source/tvision/colorsel.cpp",
    "source/tvision/drivers.cpp",
    "source/tvision/drivers2.cpp",
    "source/tvision/edits.cpp",
    "source/tvision/editstat.cpp",
    "source/tvision/fmtstr.cpp",
    "source/tvision/framelin.cpp",
    "source/tvision/grp.cpp",
    "source/tvision/hardwrvr.cpp",
    "source/tvision/help.cpp",
    "source/tvision/helpbase.cpp",
    "source/tvision/histlist.cpp",
    "source/tvision/mapcolor.cpp",
    "source/tvision/menu.cpp",
    "source/tvision/misc.cpp",
    "source/tvision/msgbox.cpp",
    "source/tvision/new.cpp",
    "source/tvision/newstr.cpp",
    "source/tvision/nmbkgrnd.cpp",
    "source/tvision/nmbutton.cpp",
    "source/tvision/nmchdrdl.cpp",
    "source/tvision/nmchkbox.cpp",
    "source/tvision/nmclrsel.cpp",
    "source/tvision/nmclustr.cpp",
    "source/tvision/nmcollct.cpp",
    "source/tvision/nmdialog.cpp",
    "source/tvision/nmdirbox.cpp",
    "source/tvision/nmdircol.cpp",
    "source/tvision/nmdsktop.cpp",
    "source/tvision/nmeditor.cpp",
    "source/tvision/nmfilcol.cpp",
    "source/tvision/nmfildlg.cpp",
    "source/tvision/nmfillst.cpp",
    "source/tvision/nmframe.cpp",
    "source/tvision/nmgroup.cpp",
    "source/tvision/nmhist.cpp",
    "source/tvision/nminptln.cpp",
    "source/tvision/nmlabel.cpp",
    "source/tvision/nmlstbox.cpp",
    "source/tvision/nmlstvwr.cpp",
    "source/tvision/nmmnubar.cpp",
    "source/tvision/nmmnubox.cpp",
    "source/tvision/nmmnupop.cpp",
    "source/tvision/nmmnuvw.cpp",
    "source/tvision/nmmulchk.cpp",
    "source/tvision/nmoutlin.cpp",
    "source/tvision/nmprmtxt.cpp",
    "source/tvision/nmrbtns.cpp",
    "source/tvision/nmrescol.cpp",
    "source/tvision/nmscoll.cpp",
    "source/tvision/nmscrbar.cpp",
    "source/tvision/nmscroll.cpp",
    "source/tvision/nmstctxt.cpp",
    "source/tvision/nmstddlg.cpp",
    "source/tvision/nmstline.cpp",
    "source/tvision/nmstrcol.cpp",
    "source/tvision/nmstrlst.cpp",
    "source/tvision/nmvalida.cpp",
    "source/tvision/nmview.cpp",
    "source/tvision/nmwindow.cpp",
    "source/tvision/palette.cpp",
    "source/tvision/popupmnu.cpp",
    "source/tvision/prntcnst.cpp",
    "source/tvision/sbkgrnd.cpp",
    "source/tvision/sbutton.cpp",
    "source/tvision/schdrdlg.cpp",
    "source/tvision/scheckbo.cpp",
    "source/tvision/sclrsel.cpp",
    "source/tvision/scluster.cpp",
    "source/tvision/sdesktop.cpp",
    "source/tvision/sdialog.cpp",
    "source/tvision/sdircoll.cpp",
    "source/tvision/sdirlist.cpp",
    "source/tvision/seditors.cpp",
    "source/tvision/sfilcoll.cpp",
    "source/tvision/sfildlg.cpp",
    "source/tvision/sfilelst.cpp",
    "source/tvision/sfinfpne.cpp",
    "source/tvision/sfinputl.cpp",
    "source/tvision/sframe.cpp",
    "source/tvision/sgroup.cpp",
    "source/tvision/shistory.cpp",
    "source/tvision/sinputli.cpp",
    "source/tvision/slabel.cpp",
    "source/tvision/slistbox.cpp",
    "source/tvision/slstview.cpp",
    "source/tvision/smenubar.cpp",
    "source/tvision/smenubox.cpp",
    "source/tvision/smenupop.cpp",
    "source/tvision/smnuview.cpp",
    "source/tvision/smulchkb.cpp",
    "source/tvision/snprintf.cpp",
    "source/tvision/soutline.cpp",
    "source/tvision/sparamte.cpp",
    "source/tvision/sradiobu.cpp",
    "source/tvision/srescoll.cpp",
    "source/tvision/sscrlbar.cpp",
    "source/tvision/sscrolle.cpp",
    "source/tvision/sstatict.cpp",
    "source/tvision/sstatusl.cpp",
    "source/tvision/sstrcoll.cpp",
    "source/tvision/sstrlst.cpp",
    "source/tvision/stddlg.cpp",
    "source/tvision/strmstat.cpp",
    "source/tvision/svalid.cpp",
    "source/tvision/sview.cpp",
    "source/tvision/swindow.cpp",
    "source/tvision/syserr.cpp",
    "source/tvision/tapplica.cpp",
    "source/tvision/tbkgrnd.cpp",
    "source/tvision/tbutton.cpp",
    "source/tvision/tchdrdlg.cpp",
    "source/tvision/tcheckbo.cpp",
    "source/tvision/tclipbrd.cpp",
    "source/tvision/tcluster.cpp",
    "source/tvision/tcmdset.cpp",
    "source/tvision/tcollect.cpp",
    "source/tvision/tdesktop.cpp",
    "source/tvision/tdialog.cpp",
    "source/tvision/tdircoll.cpp",
    "source/tvision/tdirlist.cpp",
    "source/tvision/teditor1.cpp",
    "source/tvision/teditor2.cpp",
    "source/tvision/teditwnd.cpp",
    "source/tvision/tevent.cpp",
    "source/tvision/textview.cpp",
    "source/tvision/tfildlg.cpp",
    "source/tvision/tfilecol.cpp",
    "source/tvision/tfiledtr.cpp",
    "source/tvision/tfillist.cpp",
    "source/tvision/tframe.cpp",
    "source/tvision/tgrmv.cpp",
    "source/tvision/tgroup.cpp",
    "source/tvision/thistory.cpp",
    "source/tvision/thistwin.cpp",
    "source/tvision/thstview.cpp",
    "source/tvision/tindictr.cpp",
    "source/tvision/tinputli.cpp",
    "source/tvision/tkey.cpp",
    "source/tvision/tlabel.cpp",
    "source/tvision/tlistbox.cpp",
    "source/tvision/tlstview.cpp",
    "source/tvision/tmemo.cpp",
    "source/tvision/tmenubar.cpp",
    "source/tvision/tmenubox.cpp",
    "source/tvision/tmenupop.cpp",
    "source/tvision/tmnuview.cpp",
    "source/tvision/tmouse.cpp",
    "source/tvision/tmulchkb.cpp",
    "source/tvision/tobject.cpp",
    "source/tvision/tobjstrm.cpp",
    "source/tvision/toutline.cpp",
    "source/tvision/tparamte.cpp",
    "source/tvision/tprogram.cpp",
    "source/tvision/tradiobu.cpp",
    "source/tvision/trescoll.cpp",
    "source/tvision/tresfile.cpp",
    "source/tvision/tscreen.cpp",
    "source/tvision/tscrlbar.cpp",
    "source/tvision/tscrolle.cpp",
    "source/tvision/tsortcol.cpp",
    "source/tvision/tstatict.cpp",
    "source/tvision/tstatusl.cpp",
    "source/tvision/tstrcoll.cpp",
    "source/tvision/tstrlist.cpp",
    "source/tvision/tstrview.cpp",
    "source/tvision/tsurface.cpp",
    "source/tvision/ttimerqu.cpp",
    "source/tvision/ttprvlns.cpp",
    "source/tvision/tvalidat.cpp",
    "source/tvision/tvcursor.cpp",
    "source/tvision/tvexposd.cpp",
    "source/tvision/tview.cpp",
    "source/tvision/tvtext1.cpp",
    "source/tvision/tvtext2.cpp",
    "source/tvision/tvwrite.cpp",
    "source/tvision/twindow.cpp",
};
