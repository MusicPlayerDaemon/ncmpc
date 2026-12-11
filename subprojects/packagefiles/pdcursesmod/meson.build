project(
  'PDCursesMod',
  'c',
  version: '4.5.4',
  license: 'public domain',
)

cc = meson.get_compiler('c')

# these change the ABI and must be seen by all users of curses.h
pdc_args = [
  '-DPDC_WIDE',
  '-DPDC_FORCE_UTF8',
  '-DPDC_RGB',
]

inc = include_directories('.')

pdcurses = static_library(
  'pdcurses',
  'pdcurses/addch.c',
  'pdcurses/addchstr.c',
  'pdcurses/addstr.c',
  'pdcurses/attr.c',
  'pdcurses/beep.c',
  'pdcurses/bkgd.c',
  'pdcurses/border.c',
  'pdcurses/clear.c',
  'pdcurses/color.c',
  'pdcurses/debug.c',
  'pdcurses/delch.c',
  'pdcurses/deleteln.c',
  'pdcurses/getch.c',
  'pdcurses/getstr.c',
  'pdcurses/getyx.c',
  'pdcurses/inch.c',
  'pdcurses/inchstr.c',
  'pdcurses/initscr.c',
  'pdcurses/inopts.c',
  'pdcurses/insch.c',
  'pdcurses/insstr.c',
  'pdcurses/instr.c',
  'pdcurses/kernel.c',
  'pdcurses/keyname.c',
  'pdcurses/mouse.c',
  'pdcurses/move.c',
  'pdcurses/outopts.c',
  'pdcurses/overlay.c',
  'pdcurses/pad.c',
  'pdcurses/panel.c',
  'pdcurses/printw.c',
  'pdcurses/refresh.c',
  'pdcurses/scanw.c',
  'pdcurses/scr_dump.c',
  'pdcurses/scroll.c',
  'pdcurses/slk.c',
  'pdcurses/termattr.c',
  'pdcurses/terminfo.c',
  'pdcurses/touch.c',
  'pdcurses/util.c',
  'pdcurses/window.c',
  'wincon/pdcclip.c',
  'wincon/pdcdisp.c',
  'wincon/pdcgetsc.c',
  'wincon/pdckbd.c',
  'wincon/pdcscrn.c',
  'wincon/pdcsetsc.c',
  'wincon/pdcutil.c',
  c_args: pdc_args,
  include_directories: inc,
)

pdcurses_dep = declare_dependency(
  compile_args: pdc_args,
  include_directories: include_directories('.', is_system: true),
  link_with: pdcurses,
  dependencies: cc.find_library('winmm'),
)

meson.override_dependency('pdcurses', pdcurses_dep)
